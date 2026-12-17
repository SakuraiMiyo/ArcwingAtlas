# FlightRouting · 飞机航线规划系统

## 1.1.1 · 合肥新桥与全球航线

网站沿用「航路 010」答辩页的视觉设计。页眉在 `web/src/Masthead.vue`，飞机图 `web/public/airroute-779.webp` 由答辩工程里的 777-9 模型预先渲染。页面、页眉和地图样式分别在 `style.css`、`masthead.css`、`chart.css`，浏览器无需下载三维模型。

核心 CLI 使用 C++20 标准库、CMake 和六组 CTest，默认无需数据库或网络。可选 Web 版增加 SQLite、C++ HTTP 服务和 Vue 3 地图。`v1.0.0` 标签保留纯课设工程。内置 HF 航班为模拟，全球连接是历史资料，实时观测单独查询。飞行时间不含候机。

- [答辩演示、源码和数据库讲解](docs/演示与架构.md) · [合肥演示输入](examples/hefei.txt) · [NAS 部署](NAS.md)
- **命令行**　按下文编译，运行 `.\build\windows\Debug\flight.exe --hefei`，输入 `plan HFE SYX 1 time`。不带参数继续使用 PEK 教学图。
- **Windows 包**　完整解压后运行 `Hefei-CLI.cmd`、`Run-Demo.cmd` 或 `Start-Web.cmd`。打开 [本机网站](http://127.0.0.1:8820/)，保留终端。关闭网站进程用 Ctrl+C。需要 x64 Windows 和 MSVC 运行库。
- **从源码构建网站**　使用 VS 2022 C++ x64、CMake、已引导的 vcpkg、Node 24、Python 3.10+。在仓库根目录执行 `.\tools\build-windows.ps1 -VcpkgRoot 'D:\Evn\Cpp\vcpkg'`，按本机安装位置替换路径。首次构建需网络，输出 `out/Windows`。`src/service/vcpkg.json` 只为服务配置依赖。
- **自动验收**　启动网站后执行 `python tests/http_checks.py`。浏览器验收脚本另需安装 Playwright 和 Edge。
- **更新 NAS 包**　执行 `npm --prefix web ci`、`npm --prefix web run build`、`python tools/nas-package.py`。首次容器构建需要网络。运行时除实时接口外可离线使用。

## 基础课设与手算案例

[双人分工、开发时间线与分支合并](CONTRIBUTING.md) · [可重放的命令](examples/demo.txt) · [示例数据](data/demo.tsv)

## 先运行一遍

解压整个目录，用 VS Code 打开本文件所在层。Windows 安装 Visual Studio 2022 的「使用 C++ 的桌面开发」、Windows SDK、CMake 3.21 以上。VS Code 安装 C/C++ 与 CMake Tools 后可按 F5 调试。在 PowerShell 里也可以逐条执行。

```powershell
cmake --preset windows
cmake --build --preset debug --parallel
ctest --preset debug
.\build\windows\Debug\flight.exe
```

第一行选择编译器并生成构建文件，第二行编译，第三行检查功能，最后一行启动交互。发布构建将两处 `debug` 改成 `release`，程序在 `build/windows/Release`。使用 GCC 或 Clang 和 Ninja 时依次执行 `cmake --preset ninja`、`cmake --build --preset ninja`、`ctest --preset ninja` 和 `./build/ninja/flight`。

输入 `guide`，按提示每行输入一项。依次输入 `PEK`、`SHA`、`2`、`time`、`via`、`TNA`。预期输出 F01、F02、F04，经过 TNA 和 NKG，总计 1300 km、130 分钟、中转两次。用 `quit` 退出。也可以一次运行整套答辩样例。

```powershell
Get-Content .\examples\demo.txt | .\build\windows\Debug\flight.exe --echo
```

## 用一张小图验收

```text
PEK ─ F01(40) → TNA ─ F02(40) → NKG ─ F04(50) → SHA
PEK ─ F03(100) ───────────────→ NKG
PEK ─ F05(180) ───────────────────────────────→ SHA
```

括号内为分钟。方向从左到右。距离见 `data/demo.tsv`。

|要观察什么|输入|应看到什么|
|---|---|---|
|顶点、弧及权值|`list`、`adj`|4 个机场和 5 条有向边，SHA 的出边链为空|
|邻接矩阵|`matrix time`、`matrix km`|行表示出发，列表示到达。PEK 到 SHA 为 180 或 1100，反向为 `-`|
|有向可达性|`reach SHA PEK`、`bfs PEK SHA`|反向 NO，正向可查看入队和出队，最后 YES|
|直飞与最短时间|`plan PEK SHA 0 time`、`plan PEK SHA 1 time`|180 分钟直飞，放宽后经 NKG 为 150 分钟|
|最短距离与松弛|`plan PEK SHA 2 km`、`trace PEK SHA 2 time`|距离最短仍为 1100 km 直飞，时间最短是 130 分钟|
|指定中转站|`via PEK SHA 1 time TNA`，再把 1 改成 2|第一次 NO ROUTE，第二次可行。全程共享预算|
|推荐中转站|`recommend PEK SHA 1 km`|至少中转一次，推荐 NKG，1200 km，150 分钟|
|添加和删除|`airport+ CAN`、`flight+ F06 PEK CAN 1900 180`、`reach PEK CAN`、`flight- F06`、`airport- CAN`|新航线立即可达，删除只影响当前会话|
|删除机场连带删边|`airport- NKG`、`flight- F05`、`reach PEK SHA`、`reset`|删完后不再可达，重置后恢复启动时的图|

可选参数有 `--empty`（空图）、`--data data/demo.tsv`（从文件加载）、`--batch`（逐行处理，每条命令输出 END，quit 除外）、`--echo`（回显输入）。空图与文件二选一。`guide` 只用于交互。用 `help` 显示语法。

## 从哪里读源码

|入口|职责|数据结构|
|---|---|---|
|`include/flight/routing/network.hpp`、`src/core/network.cpp`|增删机场、航班，提供只读访问|哈希表定位顶点，`std::list` 组织每个顶点的出边编号，另一张表保存航班详情|
|`include/flight/routing/reachability.hpp`、`src/core/reachability.cpp`|广度优先搜索|`std::queue` 先进先出，入队即记入已访问集合，避免环导致重复入队|
|`include/flight/routing/planner.hpp`、`src/core/planner.cpp`|查询、分层松弛、前驱回溯|数组与哈希表记录状态，返回值包含完整航段或错误类别|
|`src/data/dataset.cpp`|校验文件、构造网络|流式按行解析，失败带行号，默认样本由 CMake 从同一份 TSV 嵌入|
|`src/cli/main.cpp`、`session.cpp`、`display.cpp`|启动、命令处理、展示|在这里把文字转换成 Query，矩阵仅用于教学输出|
|`tests/`|图、规划、枚举对照、文件、命令行|正常和异常输入都能回归|

教材的链式邻接表中，顶点指向第一条弧，弧结点关联下一条弧。这里让 C++ 标准库管理双向链表结点的生命周期。机场出度就是出边链长度，入度要数所有指向它的弧。平行航班各占一条弧。邻接矩阵在查询时临时生成，主对角线为 0，无直飞为 `-`，平行边取当前指标的最小值。矩阵会丢失航班编号，所以规划始终遍历邻接表。为控制终端输出，矩阵只展示不超过 24 个机场的图。

### 为什么最多中转 K 次等于最多飞 K+1 段

起点到终点直飞有一段、零次中转。设 `D[k][met][v]` 为恰好飞 k 段到达 v 的最小代价，met 表示是否已满足途经要求。起点在第 0 层，代价为 0。普通查询一开始就满足途经要求。对上一层每个可达的 u 逐条读取出边 u→v，把「原代价 + 本段权重」与新一层的记录比较，并保存最后一段及前一层的 met。**只从上一层读取**，避免一轮松弛中连续飞多段。

在 1 到 K+1 层中选满足条件的终点。推荐模式从第 2 层开始，指定站模式只取 met 为真的记录。按前驱逆序取出航段再反转。权重相同先取段数少的，同层同价优先取末段编号字典序较小的。总量用 64 位整数。允许中间站重复，不允许飞回出发地或到达终点后再出发。普通同站查询返回零段。指定站必须不同于两端。

设 V 为机场数、E 为航班数。按哈希查找平均常数时间估算，邻接表空间 O(V+E)，BFS 时间 O(V+E)，删除机场扫描全图。分层规划时间上界 O((K+1)(V+E))，保存前驱需 O((K+1)V) 额外空间。矩阵空间 O(V²)。`tests/enumeration.cpp` 在 100 张随机小图上用穷举检查 2,400 组查询，比较可行性、最优代价及段数，另验航段连续性。

## 数据与接口约定

- 文件每行依次为 `编号 起点 终点 公里 分钟`，空格或制表符分隔，空行与以 # 起始的注释行跳过。机场自动创建，独立机场可用 `@airport CAN` 在首次引用前声明一次。
- 机场为三位大写英文字母。航段编号为 1 到 32 个 ASCII 字母、数字、下划线或短横线，全图唯一。正整数权重、不同端点，可有同起终点的不同航班。命令行加边前须先添加机场。中转上限 0 到 8 是本程序选定的范围。
- `Flight.id` 是当前图的边编号。同一航班号在不同日期的执飞记录需要独立标识。修改保存在内存，退出后丢弃。BFS 只判断是否连通，不套用中转上限。
- `flight::routing` 仅依赖标准库，`flight::datasets` 依赖前者，`flight_cli` 链接它们。其他 CMake 工程可以直接 `add_subdirectory(routing)`，再 `target_link_libraries(my_app PRIVATE flight::datasets)`。仅需算法可只链接 `flight::routing`。可用 `-DFLIGHT_ROUTING_BUILD_CLI=OFF` 关闭终端。
- 独立构建后可用 `cmake --install build/windows --config Debug --prefix ./build/sdk` 安装。外部项目在 CMake 中使用 `find_package(FlightRouting CONFIG REQUIRED)`，配置时把 `CMAKE_PREFIX_PATH` 指向安装目录。查询时保持网络只读，观察回调不得修改图。返回的行程按值保存，适合在未来的 HTTP 层转成 JSON。
