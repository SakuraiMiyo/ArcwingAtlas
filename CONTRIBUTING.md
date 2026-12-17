# ArcwingAtlas · 分工与开发记录

## 双人分工

| 成员 | 计划职责 | 代码与验收 |
| --- | --- | --- |
| [SakuraiMiyo](https://github.com/SakuraiMiyo) | 主开发，维护图结构、BFS、受限最短路、CLI、服务和构建，负责集成 | [规划算法](src/core/planner.cpp) · [穷举对照](tests/enumeration.cpp) · [命令行验收](tests/cli.cmake) |
| <img src="docs/team/zhaoxing.svg" width="56" height="56" alt="协作成员头像"><br>ZhaoXing | 协作开发，维护航班文件、机场目录与数据库、示例数据和导入测试 | [数据导入](src/data/dataset.cpp) · [数据构建](tools/build_db.py) · [示例数据](data/demo.tsv) · [导入测试](tests/dataset.cpp) |

两位成员的 Git 身份分别为 `SakuraiMiyo <2061412621@qq.com>` 与 `ZhaoXing <2025204865@qq.com>`。双方以 [network.hpp](include/flight/routing/network.hpp) 约定机场和航班字段。举例来说，文件中出现不存在的目的机场时，导入模块应指出出错的行，图结构负责拒绝无效航段。交接时用同一份样例跑通导入和查询。

## 开发时间线

ArcwingAtlas 与本地 Flight 工程共享同一份规划器源码，但两个仓库各自维护时间线。ArcwingAtlas 在 2026 年 12 月 4 日至 17 日完成两周迭代，由 SakuraiMiyo 与 ZhaoXing 分别提交，分支集成与合并由 SakuraiMiyo 完成。下表按北京时间列出节点；提交时间只说明何时保存了版本，无法推算各阶段工时。

### 本地 Flight 仓库的相关记录

| 日期 | 本地 Flight 记录 | 进展 |
| --- | --- | --- |
| 2026-12-14 | `4e10ed7`、`c171f40` | 验证虚拟时钟、球面航迹和按需 ADS-B 查询。 |
| 2026-12-14 | `eecf68f` | 在 `cpp-lab` 中完成独立的 C++ 命令行原型，验证中转上限和指定途经点。 |
| 2026-12-16 | `ba4f8b5`、`71ef4a4` | 整理本机构建环境检查、逐步编译说明和交互演示。 |
| 2026-12-17 | `122a83d`、`13cb1e6`、`6ec7f70` | 将规划库独立构建，接入航班文件和 CLI，再加入链式邻接表与矩阵展示。 |

可核对两个仓库的规划器版本。Flight 的 `122a83d:backend/routing/src/core/planner.cpp` 与 ArcwingAtlas 的 `bf0a5cd:src/core/planner.cpp` 具有相同的 Git 文件对象 ID `caae550af215efe8af4188709628ae2e2db02d84`。前一组提交保留在本地 Flight 仓库。

### ArcwingAtlas 两周迭代

2026 年 12 月 4 日至 17 日，主线从初始化到翼面修正共 41 笔提交，其中 16 笔为合并。ZhaoXing 提交了航班数据导入、合肥样例和全球机场目录的改动，其余改动与全部合并由 SakuraiMiyo 提交。上方分工表用于安排协作，个人贡献可从实际提交和评审中核对。

| 阶段 | 集成内容 | 主线节点 | 日期 |
| --- | --- | --- | --- |
| 独立 CLI | 初始化 C++20 和 CMake，集成航线图、算法、文件导入和交互查询，修复 MSVC 编码问题 | [`e1faeb1`](https://github.com/SakuraiMiyo/ArcwingAtlas/commit/e1faeb1acf023c63016ac6351ed220648acaf0e8) | 2026-12-04 ~ 12-10 |
| 合肥与全球数据 | 加入合肥新桥演示、全球机场目录、SQLite 和基于大圆航迹的备降覆盖估算 | [`4bc4e74`](https://github.com/SakuraiMiyo/ArcwingAtlas/commit/4bc4e74331a05e56b96fd0a96ca773921abe68a1) | 2026-12-11 ~ 12-12 |
| 浏览器查询 | 接入 C++ HTTP 服务、移动端地图，修正跨日期线投影 | [`cf39ffd`](https://github.com/SakuraiMiyo/ArcwingAtlas/commit/cf39ffdfd9f116c9a7f31b09cdc8d5f629847549) | 2026-12-13 ~ 12-15 |
| 打包与离线回放 | 支持 Windows 和 NAS 构建，提供上游超时时可手动选择的合肥快照 | [`e981e50`](https://github.com/SakuraiMiyo/ArcwingAtlas/commit/e981e5077823b8c49287e32622c7f492dcd26d55) | 2026-12-16 ~ 12-17 |
| 界面验收 | 统一答辩页和查询网站风格，增加窄屏跨洋路线检查 | [`87e6524`](https://github.com/SakuraiMiyo/ArcwingAtlas/commit/87e65248c739f9f98262170209c4622a2c47a97c) | 2026-12-17 |
| 机模修正 | 仅替换 777-9 页眉图，修复襟翼与主翼分离 | [`9b13cd7`](https://github.com/SakuraiMiyo/ArcwingAtlas/commit/9b13cd71b1fbcbbefc2632bd70674c2f9fc4e64a) | 2026-12-17 |

## 分支与合并记录

| 合入顺序 | 分支 | 工作与验收 |
|---|---|---|
| 起点 | `main` | 一次初始化 CMake、C++20、构建预设和编辑规则 |
| 1 | `airport-network` | 增删机场航班，BFS 处理有向边、环路和重复航班 |
| 2 | `route-planner` | 分层最短路、途经与推荐，小图穷举对照 |
| 3 | `flight-data` | 从和规划分支相同的起点开发，测试导入错误及行号 |
| 4 | `cli` | 集成查询命令，修复未登记机场与不可达提示混淆 |
| 5 | `package` | CMake 安装与包导出，配置主线和 PR 构建检查 |
| 6 | `handbook` | 构建说明、样例验收和协作流程 |
| 7 | `msvc-public-headers` | 修复外部工程读取公共头文件时的编码问题，用独立 CMake 项目验收 |
| 8 | `hefei` | 合肥新桥出发的国内航线与演示脚本 |
| 9 | `airport-catalog` | 全球机场目录和 SQLite 数据库 |
| 10 | `diversion` | 大圆距离与备降覆盖估算 |
| 11 | `query-service` | HTTP 查询和接口测试 |
| 12 | `mobile-map` | 桌面和手机航迹地图，修复跨日期线投影 |
| 13 | `nas-package` | Windows 和 NAS 打包工具 |
| 14 | `offline-snapshot` | 手动回放合肥历史观测 |
| 15 | `defense-style` | 航路 010 页面设计与窄屏测试 |
| 16 | `wing-flex` | 修复 777-9 页眉图的翼面分离 |

在仓库根目录执行以下命令。第一行看主线每次接收的任务，第二行看完整分叉，后两行查看数据分支的提交和合并时如何保留两边测试。

```powershell
git log --first-parent --oneline main
git log --graph --decorate --oneline --all
git log --oneline '46af5b6^1..46af5b6^2'
git show --cc 46af5b6 -- tests/CMakeLists.txt
```

规划分支和数据分支都在 `tests/CMakeLists.txt` 的 `routing_test(network)` 之后追加内容，合并时发生冲突。保留 `planner`、`enumeration` 和 `dataset` 三项注册，再运行 CTest 确认当时的四组测试全部通过。CLI 合入后共有五组。

## 后续开发

1. 两人在各自的克隆中使用自己的 Git 身份。以最新 main 为基础，按任务创建分支，例如 `git switch -c import-encoding`。创建分支前先在 main 上用 `git pull --ff-only` 同步。
2. 先复现现象，编写修改和回归测试。逐次执行 `cmake --preset windows`、`cmake --build --preset debug`、`ctest --preset debug`。修改命令协议时同步更新 `tests/cli.cmake` 和说明。
3. 按文件暂存，运行 `git diff --cached --check` 与 `git diff --cached`。每笔提交聚焦一个问题，例如 `fix: 兼容带字节序标记的航班文件`。保留后续评审修正，避免空提交和改写共享历史。
4. 本地协作可用 `git fetch <本地副本路径> <分支名>:<分支名>` 取回未在当前工作区检出的任务分支。审查 `git log main..<分支名>` 和 `git diff main...<分支名>` 后，切回 main，使用 `git merge --no-ff <分支名>`。替换尖括号中的占位信息后再执行。
5. 推送任务分支并在 GitHub 创建 PR。说明改动原因、影响范围和实际测试结果，由另一人审查。通过后用合并提交保留分叉，本地同步 main。未经确认不要推送主线。
6. 冲突时先用 `git status` 查看文件，逐项解决并暂存，跑完测试再使用 `git merge --continue`。若需撤销尚未完成的合并，用 `git merge --abort`。合并完成后确认工作区干净。
