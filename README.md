# ArcwingAtlas · 飞机航线规划系统

从合肥新桥飞往三亚凤凰，直飞和转机哪个更快？在内置样例里，直飞少飞 **51 公里**，经深圳中转却能少飞 **18 分钟**。这组差异可以用来观察中转次数和边权如何改变最优路径。时间只统计空中飞行，不含候机和换乘。

ArcwingAtlas 用 C++20 实现航线图、可达性查询和带中转限制的最短路径。命令行可离线运行，网页版复用同一套算法，并提供全球机场检索、航迹模拟和 ADS-B 观测查询。

[命令行手册](docs/CLI.md) · [演示与架构](docs/演示与架构.md) · [数据来源](data/world/SOURCES.md) · [NAS 部署](NAS.md) · [分工与开发记录](CONTRIBUTING.md)

![合肥新桥经深圳宝安中转至三亚凤凰的航线，网页展示航迹、总航程、飞行时间和两段航班](docs/images/hefei.png)

## 从源码运行

### Windows 命令行

安装 Git、CMake 3.21 以上和 Visual Studio 2022 的「使用 C++ 的桌面开发」组件。命令行程序只使用 C++ 标准库，无需安装数据库或前端依赖。

```powershell
git clone https://github.com/SakuraiMiyo/ArcwingAtlas.git
cd ArcwingAtlas
cmake --preset windows
cmake --build --preset debug --parallel
ctest --preset debug
.\build\windows\Debug\flight.exe --hefei
```

已下载源码时，在包含 `CMakeLists.txt` 的目录从 `cmake --preset windows` 开始。VS Code 可直接打开该目录，用 CMake Tools 选择 `windows` 预设。Linux 或 macOS 安装支持 C++20 的 GCC 或 Clang 及 Ninja 后，在仓库根目录执行以下命令。

```sh
cmake --preset ninja
cmake --build --preset ninja
ctest --preset ninja
./build/ninja/flight --hefei
```

### 合肥到三亚

在程序提示符下逐条输入。机场代码可用 `list` 查看，`help` 列出全部命令，`quit` 退出。

| 输入 | 观察结果 |
| --- | --- |
| `adj`、`matrix time` | 用邻接表和时间矩阵查看同一组有向航班 |
| `bfs HFE SYX` | 观察入队与出队，确认从合肥可达三亚 |
| `plan HFE SYX 0 time` | 限直飞，1,700 km，185 分钟 |
| `plan HFE SYX 1 time` | 经深圳，HF104 接 HF105，共 1,751 km，167 分钟 |
| `plan HFE SYX 1 km` | 允许一次中转，按距离仍选直飞 |
| `recommend HFE SYX 1 km` | 要求至少一次中转，推荐广州，共 1,717 km，179 分钟 |
| `via HFE SYX 1 time CAN` | 指定广州为中转站，整条路线共享一次中转额度 |
| `trace HFE SYX 1 time` | 查看各层松弛过程和最终选中的航段 |

试着输入 `flight- HF101` 删除直飞航班，再按距离查询，结果会改为经广州中转。继续输入 `airport- CAN` 删除广州及其关联航班，路线会改经深圳。输入 `reset` 恢复初始数据。修改仅在本次 CLI 会话生效。

也可以在 PowerShell 中一次重放 [合肥演示脚本](examples/hefei.txt)。

```powershell
Get-Content .\examples\hefei.txt | .\build\windows\Debug\flight.exe --hefei --echo
```

## 网页与本地服务

Windows 版需要上述编译环境、已引导的 vcpkg、Python 3.10+ 和 Node.js 24。将 `VCPKG_ROOT` 指向本机含 `scripts/buildsystems/vcpkg.cmake` 的目录。首次构建需要联网下载依赖。

```powershell
.\tools\build-windows.ps1 -VcpkgRoot $env:VCPKG_ROOT
.\out\Windows\Start-Web.cmd
```

保留服务终端，打开 [本机网站](http://127.0.0.1:8820/)。在另一终端执行 `python tests/http_checks.py` 检查接口。安装 Python Playwright 和 Microsoft Edge 后，可执行 `python tests/browser_checks.py` 验证桌面与手机布局。按 `Ctrl+C` 停止服务。

已有 Windows 包时，完整解压后直接运行 `Start-Web.cmd`。NAS 部署时先执行下列打包命令，再按 [Docker Compose 部署说明](NAS.md) 操作。

```powershell
npm --prefix web ci
npm --prefix web run build
python tools/nas-package.py
```

## 数据与适用范围

| 功能 | 数据和限制 |
| --- | --- |
| 合肥演示 | [6 座机场、12 条模拟航班](data/hefei.tsv)。机场真实，HF 编号和时间供教学使用 |
| 全球航线 | [SQLite 构建脚本](tools/build_db.py) 导入 8,798 座机场和 35,241 条历史航线。目录中的机场可能没有可规划的航线 |
| 航班查询 | ADS-B 显示接收站观测，覆盖受上游影响。网络不稳定时可手动回放合肥离线快照。航司状态查询另需 `FLIGHT_LH_TOKEN` |
| 跨洋模拟 | 按大圆距离和候选备降机场估算覆盖范围，演示筛除航段后最优路径如何变化。仅用于教学，不可用于实际飞行放行或购票决策 |

## 源码导航

| 模块 | 入口 | 核心思路 |
| --- | --- | --- |
| 航线图 | [network.cpp](src/core/network.cpp) | 哈希表定位机场，链式邻接表保存出边，保留同一机场对之间的多趟航班 |
| 可达性 | [reachability.cpp](src/core/reachability.cpp) | BFS 入队时标记已访问，只沿有向边前进 |
| 最短路径 | [planner.cpp](src/core/planner.cpp) | 分层 Bellman–Ford。最多中转 K 次对应最多 K+1 段，每层只读取上一层，保存前驱以回溯航班 |
| 球面计算 | [geodesy.cpp](src/core/geodesy.cpp) | 大圆距离、航迹采样和备降覆盖估算 |
| 数据与交互 | [dataset.cpp](src/data/dataset.cpp) · [session.cpp](src/cli/session.cpp) | 解析航班文件、校验输入、执行命令 |
| 网页服务 | [C++ HTTP](src/service/main.cpp) · [SQLite](src/service/catalog.cpp) · [Vue 3](web/src/App.vue) | 服务端查询目录并调用规划库，浏览器展示地图和航段 |
| 正确性验证 | [穷举对照](tests/enumeration.cpp) · [测试列表](tests/CMakeLists.txt) | 用随机小图逐条比较规划结果与穷举结果，再检查命令行和接口行为 |

仓库名为 ArcwingAtlas。CMake 包沿用 `FlightRouting`，命令行程序为 `flight`，网页服务为 `flight_server`。如需手算示例、复杂度分析和库集成方法，请看[命令行手册](docs/CLI.md)。
