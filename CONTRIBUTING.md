# 分支协作与集成

## 两人如何分工

建议主开发者维护公共数据结构、可达性、最短路、命令行、构建和最终集成。协作者负责文件导入、错误诊断、示例数据和相应测试。先对齐 `network.hpp` 中的机场与航班约定，导入模块只调用公共接口。

这份仓库从已有 C++ 源码按模块整理而成。首次集成在同一台机器、同一 Git 身份下完成。数据分支来自本地协作副本，体现两条开发路径。实际个人贡献以各成员自己的提交与评审为准。

## 当前提交如何串起来

| 合入顺序 | 分支 | 工作与验收 |
|---|---|---|
| 起点 | `main` | 一次初始化 CMake、C++20、构建预设和编辑规则 |
| 1 | `codex/airport-network` | 增删机场航班，BFS 处理有向边、环路和重复航班 |
| 2 | `codex/route-planner` | 分层最短路、途经与推荐，小图穷举对照 |
| 3 | `codex/flight-data` | 从和规划分支相同的起点开发，测试导入错误及行号 |
| 4 | `codex/cli` | 集成查询命令，修复未登记机场与不可达提示混淆 |
| 5 | `codex/package` | CMake 安装与包导出，配置主线和 PR 构建检查 |
| 6 | `codex/handbook` | 构建说明、样例验收和协作流程 |
| 7 | `codex/msvc-public-headers` | 修复外部工程读取公共头文件时的编码问题，用独立 CMake 项目验收 |

在仓库根目录执行以下命令。第一行看主线每次接收的任务，第二行看完整分叉，后两行查看数据分支的提交和合并时如何保留两边测试。

```powershell
git log --first-parent --oneline main
git log --graph --decorate --oneline --all
git log --oneline 'c2aea93^1..c2aea93^2'
git show --cc c2aea93 -- tests/CMakeLists.txt
```

规划分支和数据分支都在 `tests/CMakeLists.txt` 的 `routing_test(network)` 之后追加内容，合并时发生冲突。保留 `planner`、`enumeration` 和 `dataset` 三项注册，再运行 CTest 确认当时的四组测试全部通过。CLI 合入后共有五组。

## 后续开发

1. 两人在各自的克隆中设置真实 Git 身份。以最新 main 为基础，按任务创建分支，例如 `git switch -c fix/import-encoding`。已有远端时先在 main 上用 `git pull --ff-only` 同步。
2. 先复现现象，编写修改和回归测试。逐次执行 `cmake --preset windows`、`cmake --build --preset debug`、`ctest --preset debug`。修改命令协议时同步更新 `tests/cli.cmake` 和说明。
3. 按文件暂存，运行 `git diff --cached --check` 与 `git diff --cached`。每笔提交聚焦一个问题，例如 `fix: 兼容带字节序标记的航班文件`。保留后续评审修正，避免空提交和改写共享历史。
4. 本地协作可用 `git fetch <本地副本路径> <分支名>:<分支名>` 取回未在当前工作区检出的任务分支。审查 `git log main..<分支名>` 和 `git diff main...<分支名>` 后，切回 main，使用 `git merge --no-ff <分支名>`。替换尖括号中的占位信息后再执行。
5. 有 GitHub 远端后，改为推送任务分支并开 PR。说明改动原因、影响范围和实际测试结果，由另一人审查。通过后用合并提交保留分叉，本地同步 main。未经确认不要推送主线。
6. 冲突时先用 `git status` 查看文件，逐项解决并暂存，跑完测试再使用 `git merge --continue`。若需撤销尚未完成的合并，用 `git merge --abort`。合并完成后确认工作区干净。
