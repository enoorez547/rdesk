# 远程控制软件学习计划

面向有 C++ 开发经验、使用 Visual Studio 2026 且拥有多张 NVIDIA 显卡的开发者。以 Windows 原生开发为主线，每周投入 5～10 小时，用 24 个可独立运行、测试和复用的 Demo，逐步完成面向游戏、编码办公和运维的远程控制原型。

## 从这里开始

1. [技术路线与逐周学习安排](learning-roadmap.md)覆盖工程准备、六个技术阶段和最终集成目标。
2. [24 个 Demo 的任务设计](demo-catalog.md)包含学习内容、功能、工程分工、实施顺序、验收与测试。
3. [统一验收标准](assessment.md)提供评分、提交材料和测试记录模板。
4. [Demo 01 · Windows 系统信息查看器](demo-01-system-inspector.md)是当前练习。先创建可构建的 CMake 工程，再实现系统信息采集。

## 开发基线

| 项目 | 选择 |
| --- | --- |
| 平台 | Windows 10/11，x64，Windows SDK |
| 工具链 | Visual Studio 2026、MSVC、C++20、CMake、Git |
| 图形与媒体 | Direct3D 11、DXGI、NVENC、FFmpeg/D3D11VA 或 NVDEC、WASAPI |
| 调试与测试 | Visual Studio Debugger、GoogleTest、CTest |
| 日志与性能 | spdlog，按 Demo 选择 PIX、Nsight Graphics、WPA、GPUView 或 PresentMon |

提交测试记录时附上系统 Build、SDK、GPU 型号、驱动和实测环境。多 GPU 环境先建立 **Adapter LUID → 显示输出** 的映射。进入采集和编码阶段后，再记录 D3D11 设备与编码设备是否使用同一适配器。跨适配器路径作为对照组，单独统计复制开销。

发布学习记录时使用测试文件和合成数据，清理主机名、内网地址、凭证及与主题无关的进程信息。
