# AGENTS.md — NTC_Rebuild 构建与开发规范

## 1. 工具链与构建规则（必须遵守）

本机 `PATH` 中的默认 `qmake` 指向 MSVC 32 位套件，且存在其他不匹配的 `g++`。构建本工程**必须**显式使用已验证匹配的 Qt 5.14.1 MinGW 7.3 64 位工具链：

- Qt：`C:\Qt\Qt5.14.1\5.14.1\mingw73_64`
- 编译器：`C:\Qt\Qt5.14.1\Tools\mingw730_64`

优先使用统一构建脚本（PowerShell）：

```powershell
# 编译并运行离线单元测试与 GUI 冒烟测试
powershell -ExecutionPolicy Bypass -File scripts\build.ps1

# 干净重编并打包独立运行目录到 dist\NtcMonitor
powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Clean -Deploy
```

如需手动调用 `qmake` / `mingw32-make`，须先前置 PATH 并传入匹配的 release 配置：

```powershell
$env:PATH = 'C:\Qt\Qt5.14.1\5.14.1\mingw73_64\bin;C:\Qt\Qt5.14.1\Tools\mingw730_64\bin;' + $env:PATH
qmake.exe NtcMonitor.pro -r CONFIG+=release CONFIG-=debug_and_release CONFIG-=debug_and_release_target
mingw32-make.exe -j4
```

## 2. 工程结构

- `NtcMonitor.pro`：顶级 `subdirs` 工程，包含 `src/app/NtcMonitor.pro` 与 `tests/tests.pro`。
- `src/core/`：与界面无关的核心模块（`NtcTypes.h`、`TemperatureProtocol.*`、`AcquisitionController.*`、`SampleHistory.*`、`AlarmMonitor.*`、`CsvExporter.*`、`UsgProtocol.*`、`ScpiBackend.*`、`UsgController.*`），通过 `core.pri` 同时供主程序与单元测试复用。
- `src/app/`：Qt Widgets 桌面主程序（纯代码界面，`MainWindow.*`、`main.cpp`）。
- `tests/`：基于 `QtTest` 的离线核心测试（`tst_core.cpp` + `FakeSerialDevice`）。
- `third_party/qcustomplot/`：复用的 QCustomPlot 2.1.0 源码（普通 `QWidget` 绘制，不启用 `QCUSTOMPLOT_USE_OPENGL`，不使用原生 `QtCharts`）。修改前须先核对 `SOURCE.txt`。
- `analysis/`：原 C# V1.7 静态反编译参考、离线探针 `qt_probe` 及交接/可行性文档，保持只读参考。

## 3. 测试与硬件边界

- 所有自动化测试必须离线运行，禁止在无人值守测试中打开真实串口、向真实硬件发送命令或启动旧版 EXE。
- 核心测试：`build\tests\tst_core.exe`。
- GUI 离线冒烟测试：设置 `QT_QPA_PLATFORM=offscreen` 运行 `build\src\app\NtcMonitor.exe --smoke-test`。
- 本工程采用 `src/core`（整数 0.1 ℃ `tenths()`、接收缓存状态机 `ResponseParser`、单请求 `AcquisitionController`），修改协议或告警规则时须同步更新 `tests/tst_core.cpp`。
