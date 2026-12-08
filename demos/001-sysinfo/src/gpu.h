#pragma once

/// DXGI 适配器数、名称、Vendor ID、Device ID、专用显存、共享系统内存和软件适配器标志；
/// 每个适配器关联的输出数、输出名称和可取到的桌面尺寸。
///
/// 身份分两层, 别混用:
///   - Luid: 会话身份, 仅当前系统启动周期内有效, 重启后重置, 用于采集/编码时匹配设备;
///   - hardware_id / persistent_id: 本机持久标识, 跨重启与驱动更新稳定, 用于长期识别。
///
/// 另用 AdapterKind 区分适配器性质(物理/虚拟/软件/远程), 判定规则见设计文档。
#include <cstdint>
#include <string>
#include <vector>

#include "result.h"

namespace info {

/// 适配器性质分类。DXGI 没有权威的物理/虚拟标志, 这里是按标志位、厂商 ID 和
/// 名称启发式综合判定的结果, 规则与局限见设计文档。
enum class AdapterKind {
    Physical,  ///< 真实物理 GPU(硬件厂商经 PCIe 呈现)
    Virtual,   ///< 虚拟 GPU(虚拟机半虚拟化显卡、虚拟显示适配器等)
    Software,  ///< 软件渲染器(WARP / Microsoft Basic Render Driver)
    Remote,    ///< 远程会话适配器(RDP 等)
};

/// 分类短标签, 便于报告输出
inline const char* to_string(AdapterKind kind) {
    switch (kind) {
        case AdapterKind::Physical:
            return "physical";
        case AdapterKind::Virtual:
            return "virtual";
        case AdapterKind::Software:
            return "software";
        case AdapterKind::Remote:
            return "remote";
    }
    return "unknown";
}

/// 适配器 LUID 的完整 64 位标识, 按 Win32 LUID 布局拆成高低两段。
/// @note 会话身份: 每次系统启动都会重新分配, 不要持久化它。
struct Luid {
    uint32_t low_part;  ///< 低 32 位
    int32_t high_part;  ///< 高 32 位
};

struct Output {
    std::string name;  ///< 输出(显示器)名称
    int32_t width;     ///< 桌面宽度(像素)
    int32_t height;    ///< 桌面高度(像素)
};

struct Adapter {
    std::string name;     ///< 适配器名称
    uint32_t vendor_id;   ///< 厂商 ID
    uint32_t device_id;   ///< 设备 ID
    uint32_t sub_sys_id;  ///< PCI 子系统 ID(含子系统厂商), 与 vendor/device 一起构成硬件身份
    uint32_t revision;    ///< PCI 修订号
    Luid luid;            ///< 会话身份: 仅当前系统启动周期内有效, 重启后变化
    uint64_t dedicated_video_memory;  ///< 专用显存(字节)
    uint64_t shared_system_memory;    ///< 共享系统内存(字节)
    bool is_software;                 ///< 软件适配器标志(直接取 DXGI Flags)
    AdapterKind kind;                 ///< 适配器性质: 物理/虚拟/软件/远程

    /// 本机持久标识(模型级): PCI 硬件 ID 形式 VEN/DEV/SUBSYS/REV。
    /// 跨系统重启、驱动更新保持不变; 换成不同型号时才变化。
    /// @note 同型号多卡会拿到相同的 hardware_id。
    std::string hardware_id;

    /// 本机持久标识(实例级): 以 hardware_id 为基础, 同型号多卡时追加 "#<序号>" 区分。
    /// 同型号多卡场景下跨重启稳定, 前提是硬件拓扑与 DXGI 枚举顺序不变(见设计文档)。
    std::string persistent_id;

    uint32_t output_count;        ///< 关联输出数
    std::vector<Output> outputs;  ///< 关联输出明细
};

struct Gpu {
    uint32_t adapter_count;  ///< DXGI 适配器数
    std::vector<Adapter> adapters;

   public:
    Result<Gpu> load();
};

}  // namespace info
