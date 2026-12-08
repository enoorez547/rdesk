# Demo 01 · Windows 系统信息查看器

[返回学习计划](README.md) · [24 个 Demo](demo-catalog.md) · [统一验收标准](assessment.md)

**难度 1/10 · 预计投入 7～9 小时 · 80 分通过**

实现只读命令行程序 `SystemInspector.exe`，收集本机的系统、CPU、内存、显示适配器和进程信息。重点是建立可验证的多 GPU 和显示输出清单，为后续选择采集与编码设备做准备。本练习用 Win32 和 DXGI 枚举设备，D3D11 设备创建和 NVENC 能力探测分别在 Demo 06 和 Demo 11 实现。

## 知识讲解

### Win32 系统信息

Win32 调用常通过输出参数返回结构体，错误的判定方式取决于具体 API。`GetNativeSystemInfo` 读取架构，`GetComputerNameW` 读取主机名。可用 `Win32_OperatingSystem` 的 `Caption`、`Version`、`BuildNumber` 获取系统版本，用 `Win32_Processor.Name` 获取处理器名称，用 `GetActiveProcessorCount(ALL_PROCESSOR_GROUPS)` 统计全机活跃逻辑处理器。进阶可按处理器组输出明细。参考 [Win32 系统信息](https://learn.microsoft.com/en-us/windows/win32/sysinfo/system-information-functions)、[WMI 操作系统](https://learn.microsoft.com/en-us/windows/win32/cimwin32prov/win32-operatingsystem)、[WMI 处理器](https://learn.microsoft.com/en-us/windows/win32/cimwin32prov/win32-processor)和[活跃处理器计数](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-getactiveprocessorcount)。

`GlobalMemoryStatusEx` 要求先填写 `MEMORYSTATUSEX.dwLength`。分别报告物理内存、提交限额和调用进程的用户态虚拟地址空间。输出中标清字段口径。内存的动态值会随采样时间变化。参考 [MEMORYSTATUSEX 字段定义](https://learn.microsoft.com/en-us/windows/win32/api/sysinfoapi/ns-sysinfoapi-memorystatusex)。

### DXGI 与适配器身份

通过 `CreateDXGIFactory1` 创建工厂，用 `EnumAdapters1` 逐项获取适配器，再调用 `GetDesc1` 读取名称、PCI ID、显存、标记与 LUID。适配器可以有零个或多个 `IDXGIOutput`，用 `EnumOutputs` 和 `GetDesc` 取得关联输出。`DXGI_ERROR_NOT_FOUND` 表示遍历结束，其他失败应报告具体 API 与 `HRESULT`。参考 [适配器枚举](https://learn.microsoft.com/en-us/windows/win32/api/dxgi/nf-dxgi-idxgifactory1-enumadapters1)、[适配器字段](https://learn.microsoft.com/en-us/windows/win32/api/dxgi/ns-dxgi-dxgi_adapter_desc1)和[显示输出枚举](https://learn.microsoft.com/windows/win32/api/dxgi/nf-dxgi-idxgiadapter-enumoutputs)。

`AdapterLuid` 记录本机适配器身份，供后续采集和编码匹配。用固定宽度的十六进制高低各 8 位打印完整 64 位值，保留前导零和高半部的原始位模式。用它比较当前系统启动周期内的设备身份。若有相同型号的两张显卡，报告中仍应有两条独立记录。参考 [Microsoft LUID 定义](https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-dtyp/48cbee2a-0790-45f2-8269-931d7083b2c3)。

### 进程快照和资源管理

用 `CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0)` 获取进程快照。给 `PROCESSENTRY32W.dwSize` 赋值，再用 `Process32FirstW` 和 `Process32NextW` 遍历。把 `ERROR_NO_MORE_FILES` 当作正常结束。快照打开失败要检查 `INVALID_HANDLE_VALUE`，有效句柄由 RAII 包装调用 `CloseHandle`，DXGI COM 接口交给 `Microsoft::WRL::ComPtr`。Win32 错误保留 `GetLastError()`，DXGI 错误保留 `HRESULT`。参考 [Toolhelp32 快照](https://learn.microsoft.com/en-us/windows/desktop/ToolHelp/taking-a-snapshot-and-viewing-processes)和[`Process32FirstW`](https://learn.microsoft.com/en-us/windows/win32/api/tlhelp32/nf-tlhelp32-process32firstw)。

## 功能需求

| 模块           | 查看内容                                                                                                                                         | 边界行为                                                                                       |
| -------------- | ------------------------------------------------------------------------------------------------------------------------------------------------ | ---------------------------------------------------------------------------------------------- |
| Windows        | Windows 名称或版本、Build、系统架构、主机名                                                                                                      | 获取失败的字段显示原因，其余模块继续输出。                                                     |
| CPU            | 名称、架构、逻辑处理器数量；处理器组明细为进阶项                                                                                                 | 对多处理器组机器按全机口径统计。实时频率是可选扩展。                                           |
| 内存           | 物理总量、可用量、使用率、提交限额和用户态虚拟地址空间                                                                                           | 原始容量保存为字节，展示采用带单位的 MiB/GiB。                                                 |
| GPU 和显示输出 | DXGI 适配器数、名称、Vendor ID、Device ID、完整 LUID、专用显存、共享系统内存和软件适配器标志；每个适配器关联的输出数、输出名称和可取到的桌面尺寸 | 软件适配器单独标记。无显示输出显示 0。只在字段可用时展示尺寸，标清桌面范围与物理分辨率的口径。 |
| 进程           | 快照总数、PID、可执行文件名、按名称过滤                                                                                                          | 过滤结果显示匹配数，零匹配是合法结果。                                                         |

建议接口为默认输出完整报告，`--process <name>` 按名称子串筛选进程，`--help` 展示用法。通过测试程序或诊断选项，在同一进程内循环采集，以便检查持续性句柄和内存变化。

## 工程结构

```text
SystemInspector/
├── CMakeLists.txt
├── README.md
├── src/
│   ├── main.cpp
│   ├── core/
│   │   ├── system_info.h
│   │   ├── cpu_info.h
│   │   ├── memory_info.h
│   │   ├── gpu_info.h
│   │   └── process_info.h
│   ├── platform/windows/
│   │   ├── system_info_win.cpp
│   │   ├── cpu_info_win.cpp
│   │   ├── memory_info_win.cpp
│   │   ├── gpu_info_dxgi.cpp
│   │   └── process_info_win.cpp
│   └── utils/
│       ├── win_handle.h
│       ├── error.h
│       └── formatter.h
└── tests/
    ├── CMakeLists.txt
    └── system_info_test.cpp
```

`main.cpp` 处理参数、组织采集并输出结果。`core` 保存可测试的数据类型和接口，Windows 头文件及 COM、`HANDLE` 细节留在平台实现或资源包装。CMake 目标使用 C++20，平台模块链接 DXGI。标题、进程名和显示设备名保留 Unicode。

沿用原设计的 GPU 数据模型，显存容量字段使用 64 位字节数。`DisplayInfo` 可包含设备名、连接到桌面的标志和可用的桌面范围。

```cpp
struct GpuInfo
{
    std::wstring name;
    std::uint32_t vendorId{};
    std::uint32_t deviceId{};
    std::uint32_t luidLowPart{};
    std::int32_t luidHighPart{};
    std::uint64_t dedicatedVideoMemory{};
    std::uint64_t sharedSystemMemory{};
    bool isSoftware{};
    std::vector<DisplayInfo> displays;
};
```

## 分阶段任务

| 里程碑             | 预计投入    | 交付与检查                                                                                 |
| ------------------ | ----------- | ------------------------------------------------------------------------------------------ |
| A · 空工程         | 0.5～1 小时 | Visual Studio 打开 CMake 工程，生成 x64 `SystemInspector.exe`，Debug 和 Release 均能运行。 |
| B · 基本系统信息   | 1～1.5 小时 | 输出系统、CPU 和内存字段，用 `winver` 与任务管理器核对。                                   |
| C · GPU 和显示拓扑 | 2.5～3 小时 | 显示所有适配器、完整 LUID、显存和输出。比对至少一张带屏显卡与一张无屏显卡的报告。          |
| D · 进程和错误路径 | 1～1.5 小时 | 输出进程 PID 与名称，支持过滤。测试零匹配、操作失败提示，检查 RAII 所有权。                |
| E · 复验与提交     | 2 小时      | 运行测试矩阵和一小时循环，提交 README、构建说明、测试记录与自评分。                        |

**第一次提交只需要里程碑 A 的四项材料**：目录树、`CMakeLists.txt`、可运行的 `main.cpp`，以及 MSVC、CMake、Windows SDK 环境版本。确认构建通过后开始里程碑 B。

## 评分与通过条件

| 考核项             |    分值 |
| ------------------ | ------: |
| 工程结构和 CMake   |      10 |
| Windows 系统信息   |      10 |
| CPU 信息           |      10 |
| 内存信息           |      10 |
| DXGI GPU 枚举      |      20 |
| LUID 及显存信息    |      15 |
| 显示器关联         |      10 |
| 进程枚举与查询     |       5 |
| 异常处理与资源管理 |       5 |
| README 和测试记录  |       5 |
| **总分**           | **100** |

通过需同时达到 80 分，正确枚举所有 DXGI 适配器并输出完整 LUID，Debug/Release 均能构建运行，COM 和快照句柄均正确释放，缺少 GPU 或显示输出时程序正常结束并报告实际情况。

## 测试方法

| 用例           | 操作                                                                     | 预期结果                                                                     |
| -------------- | ------------------------------------------------------------------------ | ---------------------------------------------------------------------------- |
| 构建           | 分别从干净目录配置、构建 x64 Debug 与 Release，并执行报告和 `--help`     | 两种配置都通过，README 的步骤可复现。                                        |
| 系统和 CPU     | 用 `winver`、任务管理器 CPU 页和本机 CIM 输出对照                        | 版本、Build、架构、CPU 名称、逻辑处理器数量吻合。                            |
| 单 NVIDIA GPU  | 在单显卡机器或仅暴露一张硬件显卡的环境运行                               | 硬件适配器识别准确，实际枚举到的软件适配器单独标记。                         |
| 多 GPU 和 LUID | 在同次系统启动中运行两次，分别对照独立 DXGI 枚举或 GPU 工具结果          | 每个适配器有独立记录，LUID 的 64 位与独立 DXGI 结果一致；同型号也可区分。    |
| 无显示器的 GPU | 在至少一张适配器没有连接显示器的机器上采集                               | 该适配器仍列出，无输出时报 0。                                               |
| 多显示器       | 连接两块以上显示器，改变 Windows 显示布局后重新采集                      | 输出归属、数量和可用的桌面区域与实际布局匹配。                               |
| 软件适配器     | 使用存在可枚举软件适配器的环境，并对软件标志判断做单测                   | 软件标志以 DXGI Flags 为准，未枚举到软件适配器的环境如实记录。               |
| 内存           | 在空闲和明显内存负载下分别与任务管理器或性能工具对照                     | 总量和趋势合理，动态采样差异及不同字段的统计口径有说明。                     |
| 进程与搜索     | 启动一个已知测试进程，再做同名筛选、无匹配筛选并关闭进程                 | 已知 PID 和名称准确。重做快照能看到退出变化。进程总数允许有动态差异。        |
| 异常分支       | 用测试替身模拟枚举结束、空输出和失败 `HRESULT`，再以普通用户运行         | 正常结束和错误可区分，其他模块继续输出。                                     |
| 持续采集       | 在同一进程每秒采集一次，持续一小时，预热后按固定间隔记录句柄数和专用内存 | 完成约 3,600 次采集，无崩溃，资源指标无持续增长。结合 COM 和句柄所有权检查。 |

## 扩展挑战

- 导出 JSON 报告，容量保留字节数，LUID 保留固定宽度的字符串。
- 监听显示器或适配器拓扑变化，更新 GPU 与显示器树形视图。
- 为 GPU 设计本机持久标识，记录系统重启和硬件变更时的识别行为（实现与行为矩阵见 [GPU 持久标识设计](demo-01-gpu-identity.md)）。
