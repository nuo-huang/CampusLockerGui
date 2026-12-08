# 校园智能快递柜

C++17 · Qt 5 Widgets · CMake 3.16+。Windows 输出为 `bin/My_App.exe`，Release 不弹出控制台。

## Qt Creator

1. 用 Qt 安装器安装 Qt 5 的 **MinGW 64-bit** 套件以及该套件配套的 MinGW 编译器（不要混用 MSVC 或其他架构）。
2. 打开根目录 `CMakeLists.txt`，选择对应 Qt 5 MinGW Kit。若 CMake 找不到 Qt，在 CMake 配置中设置 `CMAKE_PREFIX_PATH` 为 Qt 套件根目录，例如 `C:/Qt/Qt5.14.2/5.14.2/mingw73_64`。
3. 选择 Release，点击构建及运行，目标为 `My_App`。

## CLion

1. 在 `Settings → Build, Execution, Deployment → Toolchains` 新建/选择 MinGW 工具链，指向与 Qt 5 匹配的 MinGW 安装。
2. 在 `Settings → Build, Execution, Deployment → CMake` 新建 Release Profile，选用此工具链，在 CMake options 中填 `-DCMAKE_PREFIX_PATH=C:/Qt/Qt5.14.2/5.14.2/mingw73_64`（路径按实际安装调整）。切换编译器时使用新构建目录或重置 CMake 缓存。
3. 运行目标 `My_App`。若 IDE 启动报告缺少 Qt DLL，把 Qt 套件的 `bin` 和匹配 MinGW 的 `bin` 加入运行配置的 `PATH`，或先按下方部署。

也可在 PowerShell 中构建，先确保 `cmake` 和 `mingw32-make`、匹配的 `g++` 都在 `PATH`：

```powershell
cmake -S . -B build-release -G 'MinGW Makefiles' -DCMAKE_BUILD_TYPE=Release '-DCMAKE_PREFIX_PATH=C:/Qt/Qt5.14.2/5.14.2/mingw73_64'
cmake --build build-release --parallel
```

## 部署 Windows EXE

从匹配的 Qt MinGW 环境运行（将路径替换为本机路径，保持 Release 构建）：

```powershell
& 'C:/Qt/Qt5.14.2/5.14.2/mingw73_64/bin/windeployqt.exe' --release --compiler-runtime '.\bin\My_App.exe'
```

分发整个 `bin` 目录（包括 DLL 和 `platforms/qwindows.dll`），不要只复制 `.exe`。开柜动画仅是界面反馈，不控制实体柜门。

## 接入原始 CampusLockerDay2

**新构建默认连接原版 Day2。** CMake 把 `CampusLockerDay2/LockerCell.cpp` 和 `LockerService.cpp` 编入 `My_App`；Day2 升级了随机取件码生成和优先格口分配机制，其他业务规则保持不变。如旧构建仍显示「界面预览」，请在 CMake Profile 中加 `-DCAMPUS_LOCKER_WITH_SERVICE=ON` 后重新配置。核心若放在其他目录，可通过 `-DCAMPUS_LOCKER_CORE_DIR=C:/path/to/core` 指定。

`src/LockerServiceAdapter.cpp` 只转发原服务方法并转换显示数据：矩阵只接收格口编号、空闲状态和单号。启动和重置时创建新的 `LockerService` 实例。

存件模式可点击任意格口，再次点击取消。Day2 优先分配所选空柜；若所选格口已占用或未选择，则从 01 号开始分配首个空柜。存取输入原样交给 Day2 校验，扫描仅在存件成功后演示服务返回的实际格口。取件页只有取件码输入框。存件凭证和演示日志显示真实取件码，生产环境应限制日志访问。

### 接入后验收

- 启动时随机存入 1–8 个虚构演示包裹，格口随机且不重复；重置后 12 格全空。演示存件与手动存件日志均显示格口、单号、收件人及六位随机取件码（100000–999999）；当前待取包裹的取件码互不重复。取件后旧码失效，但未来可能被随机重新分配。
- 存件成功后扫描至实际格口并开柜，使用率平滑上涨；重复单号、空输入及满柜由服务返回对应错误。
- 输入有效取件码后格口恢复空闲，错误码不改变状态；下一次存件由服务重新分配首个空柜。
- 重置清除旧凭证、输入框和日志，取消动画；清空日志不会改变柜体状态。
