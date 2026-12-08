#include "gpu.h"

#include <dxgi1_2.h>
#include <windows.h>

#include <cstdint>
#include <format>
#include <initializer_list>
#include <map>
#include <string>
#include <utility>

#include "result.h"
#include "utf8.h"


namespace {

/// 只把 ASCII 大写转小写, 用于名称启发式匹配(虚拟显卡名称都是 ASCII)
std::string to_lower_ascii(std::string text) {
    for (char& c : text) {
        if (c >= 'A' && c <= 'Z') {
            c = static_cast<char>(c - 'A' + 'a');
        }
    }
    return text;
}

bool contains_any(const std::string& text, std::initializer_list<const char*> needles) {
    for (const char* needle : needles) {
        if (text.find(needle) != std::string::npos) {
            return true;
        }
    }
    return false;
}

/// 判定适配器性质。DXGI 没有权威的物理/虚拟标志, 按优先级做启发式分类。
info::AdapterKind classify_adapter(uint32_t flags, uint32_t vendor_id, const std::string& name) {
    if ((flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0) {
        return info::AdapterKind::Software;
    }
    if ((flags & DXGI_ADAPTER_FLAG_REMOTE) != 0) {
        return info::AdapterKind::Remote;
    }

    const std::string lower = to_lower_ascii(name);
    if (contains_any(lower, {"remote"})) {
        return info::AdapterKind::Remote;
    }

    // 已知虚拟化/模拟显卡厂商(含 Microsoft 的非 WARP 视频设备)
    switch (vendor_id) {
        case 0x15AD:  // VMware SVGA
        case 0x80EE:  // VirtualBox VBoxVGA/SVGA
        case 0x1AB8:  // Parallels
        case 0x1B36:  // Red Hat / QXL
        case 0x1AF4:  // Red Hat / Virtio-GPU
        case 0x1234:  // QEMU / Bochs 标准 VGA
        case 0x1414:  // Microsoft(Hyper-V 视频 / 远程显示等)
            return info::AdapterKind::Virtual;
        default:
            break;
    }

    if (contains_any(lower, {"virtual", "hyper-v", "vmware", "virtualbox", "parallels", "qxl",
                             "indirect", "parsec"})) {
        return info::AdapterKind::Virtual;
    }

    return info::AdapterKind::Physical;
}

Result<info::Adapter> load_adapter(IDXGIAdapter1* adapter) {
    DXGI_ADAPTER_DESC1 desc{};
    HRESULT hr = adapter->GetDesc1(&desc);
    if (FAILED(hr)) {
        return fail(static_cast<uint32_t>(hr), "IDXGIAdapter1::GetDesc1");
    }

    info::Adapter adapter_info{};
    adapter_info.name = from_utf16(desc.Description);
    adapter_info.vendor_id = desc.VendorId;
    adapter_info.device_id = desc.DeviceId;
    adapter_info.sub_sys_id = desc.SubSysId;
    adapter_info.revision = desc.Revision;
    adapter_info.luid.low_part = static_cast<uint32_t>(desc.AdapterLuid.LowPart);
    adapter_info.luid.high_part = static_cast<int32_t>(desc.AdapterLuid.HighPart);
    adapter_info.dedicated_video_memory = desc.DedicatedVideoMemory;
    adapter_info.shared_system_memory = desc.SharedSystemMemory;
    adapter_info.is_software = (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0;
    adapter_info.kind = classify_adapter(desc.Flags, desc.VendorId, adapter_info.name);

    for (UINT index = 0;; ++index) {
        IDXGIOutput* output = nullptr;
        hr = adapter->EnumOutputs(index, &output);
        if (hr == DXGI_ERROR_NOT_FOUND) {
            break;  // 没有更多输出
        }
        if (FAILED(hr)) {
            return fail(static_cast<uint32_t>(hr), "IDXGIAdapter1::EnumOutputs");
        }

        DXGI_OUTPUT_DESC output_desc{};
        hr = output->GetDesc(&output_desc);
        if (FAILED(hr)) {
            output->Release();
            return fail(static_cast<uint32_t>(hr), "IDXGIOutput::GetDesc");
        }

        // 可取到的桌面尺寸: 输出在桌面坐标系里占据的矩形
        const RECT& rect = output_desc.DesktopCoordinates;
        adapter_info.outputs.push_back({from_utf16(output_desc.DeviceName),
                                        static_cast<int32_t>(rect.right - rect.left),
                                        static_cast<int32_t>(rect.bottom - rect.top)});
        output->Release();
    }

    adapter_info.output_count = static_cast<uint32_t>(adapter_info.outputs.size());
    return ok(adapter_info);
}

/// 模型级持久标识: 仿 Windows PnP 的 PCI 硬件 ID
/// 形如 PCI\VEN_10DE&DEV_2882&SUBSYS_51611462&REV_A1
std::string make_hardware_id(const info::Adapter& adapter) {
    return std::format("PCI\\VEN_{:04X}&DEV_{:04X}&SUBSYS_{:08X}&REV_{:02X}", adapter.vendor_id,
                       adapter.device_id, adapter.sub_sys_id,
                       static_cast<uint32_t>(adapter.revision) & 0xFFu);
}

}  // namespace

Result<info::Gpu> info::Gpu::load() {
    IDXGIFactory1* factory = nullptr;
    HRESULT hr = CreateDXGIFactory1(IID_PPV_ARGS(&factory));
    if (FAILED(hr)) {
        return fail(static_cast<uint32_t>(hr), "CreateDXGIFactory1");
    }

    info::Gpu gpu{};
    for (UINT index = 0;; ++index) {
        IDXGIAdapter1* adapter = nullptr;
        hr = factory->EnumAdapters1(index, &adapter);
        if (hr == DXGI_ERROR_NOT_FOUND) {
            break;  // 没有更多适配器
        }
        if (FAILED(hr)) {
            factory->Release();
            return fail(static_cast<uint32_t>(hr), "IDXGIFactory1::EnumAdapters1");
        }

        auto loaded = load_adapter(adapter);
        adapter->Release();
        if (!loaded) {
            factory->Release();
            return propagate(loaded.take_error());
        }
        gpu.adapters.push_back(std::move(loaded.value()));
    }

    // 本机持久标识: 先算模型级 hardware_id, 再对同型号多卡追加实例序号
    for (auto& adapter : gpu.adapters) {
        adapter.hardware_id = make_hardware_id(adapter);
    }

    std::map<std::string, uint32_t> occurrences;
    for (const auto& adapter : gpu.adapters) {
        ++occurrences[adapter.hardware_id];
    }

    std::map<std::string, uint32_t> ordinal;
    for (auto& adapter : gpu.adapters) {
        if (occurrences[adapter.hardware_id] > 1) {
            const uint32_t instance = ordinal[adapter.hardware_id]++;
            adapter.persistent_id = std::format("{}#{}", adapter.hardware_id, instance);
        } else {
            adapter.persistent_id = adapter.hardware_id;
        }
    }

    gpu.adapter_count = static_cast<uint32_t>(gpu.adapters.size());
    factory->Release();
    return ok(gpu);
}
