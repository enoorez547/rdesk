#define NOMINMAX

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <format>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include "cpu.h"
#include "gpu.h"
#include "memory.h"
#include "proecss.h"
#include "system.h"

namespace {

/// 只把 ASCII 大写转小写, 用于进程名子串匹配
std::string to_lower_ascii(std::string text) {
    for (char& c : text) {
        if (c >= 'A' && c <= 'Z') {
            c = static_cast<char>(c - 'A' + 'a');
        }
    }
    return text;
}

/// 字节数转人读单位(MiB/GiB/TiB)
std::string human_size(uint64_t bytes) {
    constexpr double k_mib = 1024.0 * 1024.0;
    constexpr double k_gib = k_mib * 1024.0;
    constexpr double k_tib = k_gib * 1024.0;
    const double value = static_cast<double>(bytes);
    if (value >= k_tib) {
        return std::format("{:.2f} TiB", value / k_tib);
    }
    if (value >= k_gib) {
        return std::format("{:.2f} GiB", value / k_gib);
    }
    return std::format("{:.1f} MiB", value / k_mib);
}

const char* arch_name(info::Arch arch) {
    switch (arch) {
        case info::Arch::X64_86:
            return "x86";
        case info::Arch::Amd64:
            return "x64";
        case info::Arch::Ia64:
            return "IA64";
        case info::Arch::Arm:
            return "ARM";
        case info::Arch::Arm64:
            return "ARM64";
    }
    return "unknown";
}

void print_error(const Error& error) { std::cout << std::format("  获取失败: {}\n", error); }

void print_system() {
    std::cout << "== 系统 ==\n";
    auto result = info::System{}.load();
    if (!result) {
        print_error(result.err());
        std::cout << '\n';
        return;
    }
    const auto& system = result.value();
    std::cout << std::format("  计算机名: {}\n", system.computer_name);
    std::cout << std::format("  Build:    {}\n", system.build_number);
    std::cout << '\n';
}

void print_cpu() {
    std::cout << "== CPU ==\n";
    auto result = info::Cpu{}.load();
    if (!result) {
        print_error(result.err());
        std::cout << '\n';
        return;
    }
    const auto& cpu = result.value();
    std::cout << std::format("  名称:       {}\n", cpu.name);
    std::cout << std::format("  架构:       {}\n", arch_name(cpu.arch));
    std::cout << std::format("  逻辑处理器: {}\n", cpu.count);
    std::cout << '\n';
}

void print_memory() {
    std::cout << "== 内存 ==\n";
    auto result = info::Memory{}.load();
    if (!result) {
        print_error(result.err());
        std::cout << '\n';
        return;
    }
    const auto& memory = result.value();
    std::cout << std::format("  物理总量:       {}\n", human_size(memory.total_physical));
    std::cout << std::format("  可用量:         {}\n", human_size(memory.free_physical));
    std::cout << std::format("  使用率:         {}%\n", memory.used_percent);
    std::cout << std::format("  提交限额:       {}\n", human_size(memory.commit_limit));
    std::cout << std::format("  用户态虚拟空间: {}\n", human_size(memory.virtual_space));
    std::cout << '\n';
}

void print_gpu() {
    std::cout << "== GPU / 显示输出 ==\n";
    auto result = info::Gpu{}.load();
    if (!result) {
        print_error(result.err());
        std::cout << '\n';
        return;
    }
    const auto& gpu = result.value();
    std::cout << std::format("  适配器数: {}\n", gpu.adapter_count);
    for (std::size_t index = 0; index < gpu.adapters.size(); ++index) {
        const auto& adapter = gpu.adapters[index];
        std::cout << std::format("\n  [{}] {}\n", index, adapter.name);
        std::cout << std::format("      性质:            {} (软件标志={})\n",
                                 info::to_string(adapter.kind), adapter.is_software);
        std::cout << std::format(
            "      VendorId/DeviceId: 0x{:04X}/0x{:04X}  SubSysId: 0x{:08X}  Revision: 0x{:04X}\n",
            adapter.vendor_id, adapter.device_id, adapter.sub_sys_id, adapter.revision);
        std::cout << std::format("      LUID:            {:08X}:{:08X}\n",
                                 static_cast<uint32_t>(adapter.luid.high_part),
                                 adapter.luid.low_part);
        std::cout << std::format("      专用显存:        {}\n",
                                 human_size(adapter.dedicated_video_memory));
        std::cout << std::format("      共享系统内存:    {}\n",
                                 human_size(adapter.shared_system_memory));
        std::cout << std::format("      hardware_id:     {}\n", adapter.hardware_id);
        std::cout << std::format("      persistent_id:   {}\n", adapter.persistent_id);
        if (adapter.outputs.empty()) {
            std::cout << "      输出:            0\n";
        } else {
            std::cout << std::format("      输出:            {}\n", adapter.output_count);
            for (const auto& output : adapter.outputs) {
                if (output.width > 0 && output.height > 0) {
                    std::cout << std::format("        {}  {}x{}\n", output.name, output.width,
                                             output.height);
                } else {
                    std::cout << std::format("        {}  (尺寸不可用)\n", output.name);
                }
            }
        }
    }
    std::cout << '\n';
}

void print_processes(bool filtered, const std::string& filter) {
    std::cout << "== 进程 ==\n";
    auto result = info::ProcessList{}.load();
    if (!result) {
        print_error(result.err());
        std::cout << '\n';
        return;
    }
    const auto& list = result.value();
    std::cout << std::format("  快照总数: {}\n", list.total);

    if (!filtered) {
        for (const auto& process : list.items) {
            std::cout << std::format("  {:>6}  {}\n", process.pid, process.name);
        }
        std::cout << '\n';
        return;
    }

    const std::string needle = to_lower_ascii(filter);
    std::vector<const info::Process*> matches;
    for (const auto& process : list.items) {
        if (to_lower_ascii(process.name).find(needle) != std::string::npos) {
            matches.push_back(&process);
        }
    }
    std::cout << std::format("  过滤 \"{}\" 匹配: {}\n", filter, matches.size());
    for (const auto* process : matches) {
        std::cout << std::format("  {:>6}  {}\n", process->pid, process->name);
    }
    std::cout << '\n';
}

void print_usage(const char* program) {
    std::cout << std::format(
        "用法: {} [选项]\n"
        "  (无选项)          输出完整系统信息报告\n"
        "  --process <名称>  按可执行文件名子串筛选进程\n"
        "  -h, --help        显示本帮助\n",
        program);
}

}  // namespace

int main(int argc, char** argv) {
    SetConsoleOutputCP(CP_UTF8);

    bool filtered = false;
    std::string filter;

    for (int index = 1; index < argc; ++index) {
        const std::string_view argument = argv[index];
        if (argument == "-h" || argument == "--help") {
            print_usage(argv[0]);
            return 0;
        }
        if (argument == "--process") {
            if (index + 1 >= argc) {
                std::cerr << "--process 缺少参数\n";
                print_usage(argv[0]);
                return 1;
            }
            filter = argv[++index];
            filtered = true;
            continue;
        }
        std::cerr << std::format("未知参数: {}\n", argument);
        print_usage(argv[0]);
        return 1;
    }

    print_system();
    print_cpu();
    print_memory();
    print_gpu();
    print_processes(filtered, filter);
    return 0;
}
