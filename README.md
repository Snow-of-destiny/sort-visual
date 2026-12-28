# 排序算法可视化演示系统（Sort Visualizer）

> 计算机科学基础课程研讨大作业 · sort-visual 小组（5 人）
>
> 用 C11 + Win32 API/GDI 把排序算法从“黑盒代码”变成可以**逐步观察、逐步讲解**的动画过程：每一次比较、交换、移动都有颜色、有说明、有计数。

[![Language](https://img.shields.io/badge/language-C11-blue.svg)](https://en.cppreference.com/w/c)
[![Platform](https://img.shields.io/badge/platform-Windows%2010%2F11-lightgrey.svg)]()
[![GUI](https://img.shields.io/badge/GUI-Win32%20%2F%20GDI-0078D4.svg)]()
[![License](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)

## 目录

- [项目简介](#项目简介)
- [功能特性](#功能特性)
- [界面截图](#界面截图)
- [环境要求与构建](#环境要求与构建)
- [运行与操作](#运行与操作)
- [项目结构](#项目结构)
- [算法与统计口径](#算法与统计口径)
- [测试与验收](#测试与验收)
- [文档](#文档)
- [Git 协作记录](#git-协作记录)
- [团队成员](#团队成员)
- [许可证](#许可证)

## 项目简介

排序是数据结构课程的核心内容，但课本上的伪代码和静态示意图很难让学生看清“数据在每一步发生了什么”。本项目实现了一个**零第三方依赖**的 Windows 桌面程序：

- 用 **5 种经典排序算法**（冒泡、选择、插入、快速、归并）对同一组数据排序；
- 以**事件流 + 快照**的方式完整记录排序过程，支持**单步执行**与**自动播放**；
- 柱状图用颜色区分**待排序、比较中、交换中、已就位、基准 pivot**；
- 界面实时显示**比较次数、交换次数、移动次数、当前步骤与进度**，并给出中文步骤说明；
- 支持**预设数据集**（随机/升序/降序/全部相同）与**自定义输入**，并对非法输入给出中文提示。

程序为固定 1280×800 客户区、DPI 感知，使用 GDI 双缓冲绘制，播放过程无闪烁。

## 功能特性

| 模块 | 功能 |
|---|---|
| 算法核心 | 冒泡（提前退出优化）、选择、插入（移位优化）、快速（中间元素基准 + Lomuto 分区）、归并（辅助数组回写），统一输出 `StepEvent` 事件流 |
| 过程录制 | 数据每次变化时保存快照；事件与快照分离存储，支持任意步骤回看；超过 20 万事件自动截断并提示 |
| 数据规模 | 5–200 个元素；内置 10/20/50/100 快捷规模与 `+/-` 微调 |
| 数据预设 | 随机、升序、降序、全部相同；自定义输入支持逗号/中文逗号/分号/空格等分隔，1–999 的正整数，最多 200 个 |
| 播放控制 | 单步、自动播放/暂停、慢/中/快三档速度（800/320/90 ms），播放到末尾自动停止，支持重置 |
| 可视化 | 圆角柱状图、数值标签（n≤24）、下标刻度、图例、横向网格、进度条 |
| 统计 | 比较次数、交换次数、移动次数与事件流严格一致（交换计 2 次移动，插入/归并回写各计 1 次移动） |
| 输入校验 | 空输入回退预设；非法字符、越界数值、超量输入均有明确中文错误提示，且不破坏当前数据 |
| 界面 | 自绘控件（下拉菜单、步进器、芯片按钮）、微软雅黑 UI、快捷键（空格/→/R） |

## 界面截图

**快速排序单步调试：黄色为正在比较，红色为交换，紫色为基准，绿色为已就位。**

![主界面](docs/images/screenshot_main.png)

**算法下拉菜单：五种算法一键切换，切换后自动重新录制事件流。**

![算法菜单](docs/images/screenshot_menu.png)

**归并排序执行中：左右两段比较，日志与统计实时更新。**

![归并排序](docs/images/screenshot_merge.png)

**排序完成：全部柱体变绿，底部汇总比较/交换/移动次数。**

![排序完成](docs/images/screenshot_done.png)

更多截图（非法输入提示、200 元素压力测试）见 [docs/images/README.md](docs/images/README.md)。

## 环境要求与构建

### 环境要求

- Windows 10 / 11（x64）
- 以下任一工具链：
  - **Visual Studio 2022 / 2026**（MSVC + Windows SDK，推荐，课程统一环境）
  - MinGW-w64 gcc（`make` 构建，可选）
  - TinyCC 0.9.27 x86_64（无 MSVC 时的轻量备选，见 `build_tcc.bat`）
- 无任何第三方运行库；程序只链接 `user32.lib`、`gdi32.lib`

### 方式一：MSVC 一键构建（推荐）

打开 **“x64 Native Tools Command Prompt for VS 2022 / 2026”**，进入仓库根目录：

```bat
build.bat
```

产物：

```text
build\sort_visual.exe   :: 主程序
build\test_sort.exe     :: 算法与数据模块测试
build\test_player_datasets.exe :: 播放状态机、数据集与边界回归测试（E 交付，已纳入）
```

> PR #3 前基线复验：Visual Studio 2026 / MSVC 19.52.37032（x64），`build.bat` 退出码 0，`build\test_sort.exe` 输出 `PASS: 1119   FAIL: 0`，日志见 [docs/evidence/msvc-build.txt](docs/evidence/msvc-build.txt)。
>
> **阶段复验（2026-12-27，PR #3 合并后的 main `34d2bdd`）**：MSVC 19.44.35230（x64），`build.bat` 退出码 0，`build\test_sort.exe` 输出 `PASS: 1157   FAIL: 0`，日志见 [docs/evidence/final-msvc-build-2026-12-27.txt](docs/evidence/final-msvc-build-2026-12-27.txt)。
>
> **当前测试集复验（2026-12-28）**：纳入成员 E 提交的独立专项测试后，`build.bat` 同时生成 `build\test_player_datasets.exe`；`test_sort.exe` 的 1157 条断言与此专项的 563 条断言均通过（合计 1720 条），详见 [docs/evidence/msvc-build-2026-12-28.txt](docs/evidence/msvc-build-2026-12-28.txt)。随后的一致性修订已完成重新构建与同样 1720/1720 断言复验。

等价的单条命令（与设计文档一致）：

```bat
cl /utf-8 /DUNICODE /D_UNICODE /W3 /O2 main.c ^
   ui\window.c ui\render.c ^
   core\sort.c core\recorder.c core\metrics.c ^
   player.c datasets.c ^
   /Fe:sort_visual.exe user32.lib gdi32.lib
```

### 方式二：MinGW-w64 / Make

```bash
make          # 生成 sort_visual.exe、test_sort.exe 与 test_player_datasets.exe
make test     # 运行两套自动化测试
make clean
```

### 方式三：TinyCC 备用构建

确认 `tcc.exe` 已加入 `PATH` 后执行：

```bat
build_tcc.bat
```

> 说明：TinyCC 仅用于无 Visual Studio 环境的快速验证；正式提交以 MSVC 构建为准。

## 运行与操作

```text
双击 build\sort_visual.exe（或 make 生成的 sort_visual.exe）
```

启动后默认载入 20 个随机数据，可：

1. 在左上角下拉框选择算法；
2. 调整数据规模、选择预设或输入自定义数据，点击 **载入 / 重置**（输入框为空时保留当前数组，只回到第 1 步；按 `R` 会清空自定义输入并按当前预设重新生成）；
3. 点击 **单步执行** 或 **自动播放** 观察排序过程，可随时暂停、调速；
4. 播放结束后点击 **自动播放** 会从头重新演示。

**快捷键：**

| 按键 | 功能 |
|---|---|
| `空格` | 自动播放 / 暂停 |
| `→` | 单步执行 |
| `R` | 清空自定义输入并按当前预设重新生成数据 |

> 快捷键由主窗口接收；在自定义输入框内按键属于文本输入，请先点击主界面空白处再使用上述快捷键。

**演示模式（用于截图/展示）：**

```bat
sort_visual.exe --demo
```

固定算法为快速排序、20 个元素、随机种子 7，并定位到 55% 进度，方便快速展示完整配色。

## 项目结构

```text
sort-visual/
├─ main.c                    # 入口：WinMain，解析 --demo
├─ datasets.c/.h             # 预设数据生成、自定义输入解析与校验
├─ player.c/.h               # 播放状态机（cur/total/playing/speed）
├─ core/                     # 与界面无关的算法核心
│  ├─ sort.c/.h              # 五种排序算法，产出 StepEvent
│  ├─ recorder.c/.h          # 事件流 + 快照录制
│  └─ metrics.c/.h           # 比较/交换/移动计数
├─ ui/                       # Win32 界面层
│  ├─ window.c/.h            # 窗口过程、消息处理、动作分发
│  ├─ render.c/.h            # 全部 GDI 绘制（双缓冲）
│  ├─ app.h                  # 应用状态与控件 ID
│  └─ style.h                # 颜色与字体规范
├─ tests/
│  ├─ test_sort.c            # 算法/录制/数据集测试（1157 条断言）
│  └─ test_player_datasets.c # 播放/数据集/边界回归测试（563 条断言，E 交付）
├─ tools/                    # 截图与 UI 冒烟测试脚本（PowerShell）
├─ docs/                     # 设计文档配图、验收报告、Git 说明
├─ build.bat                 # MSVC 一键构建
├─ build_tcc.bat             # TinyCC 备用构建
├─ Makefile                  # MinGW-w64 构建
├─ Project_Requirements_and_Design.md
├─ AI_Prompts_Log.md
├─ LICENSE
└─ README.md
```

**分层原则：** `core/` 不包含任何 `windows.h`，可独立编译与测试；`ui/` 只消费事件与快照，不反向依赖算法实现。新增算法只需实现 `xxxSort(int* a, int n, StepRecord* rec, Metric* m)` 并注册到 `ui` 的下拉框。

## 算法与统计口径

| 算法 | 平均时间复杂度 | 最坏 | 额外空间 | 稳定性 | 实现要点 |
|---|---|---|---|---|---|
| 冒泡排序 | O(n²) | O(n²) | O(1) | 稳定 | 相邻逆序交换；一轮无交换提前结束 |
| 选择排序 | O(n²) | O(n²) | O(1) | 不稳定 | 每轮扫描最小值下标，最后交换一次 |
| 插入排序 | O(n²) | O(n²) | O(1) | 稳定 | 已排序前缀内移位，移位记 `OVERWRITE` |
| 快速排序 | O(n log n) | O(n²) | O(log n) 栈 | 不稳定 | 中间元素作 pivot 移至右端，Lomuto 单指针分区 |
| 归并排序 | O(n log n) | O(n log n) | O(n) | 稳定 | 自顶向下分治，临时数组归并后逐位回写 |

**统计口径（与 `core/metrics.h` 注释一致）：**

- **比较次数**：每一次元素间大小比较（含与 pivot 的比较）；
- **交换次数**：每一次 `swap(a[i], a[j])`；
- **移动次数**：一次交换记 **2** 次移动；插入排序每次移位记 **1** 次，且每轮把待插入元素写回主数组也记 **1** 次（即使该轮没有发生移位）；归并排序回写主数组每个位置记 **1** 次（临时数组内部写入不计入）；
- 界面右侧的实时统计通过重放 `0..cur` 的事件得到，因此**任意时刻的统计与最终汇总完全一致**。

## 测试与验收

### 自动化测试

```bat
build\test_sort.exe
build\test_player_datasets.exe
```

覆盖内容：

- 5 种算法 × 6 种规模（0/1/2/5/20/60）× 5 种数据形态（随机/升序/降序/全相同/含重复）的排序正确性与稳定性检查；
- n=200 的边界用例；
- 统计口径专项：冒泡有序数组比较 n−1 次、插入有序数组移动 n−1 次、快速排序全相同数组比较次数大于 0、归并与插入的移动计数；
- 录制器快照/事件一致性、截断保护；
- 每步快照与 `EV_SWAP`/`EV_OVERWRITE` 事件的转移一致性、`INT_MIN`/`INT_MAX` 极值、`recCreate`/`recSnapshot` 边界与 20 万事件上限的真实截断测试；
- 快速排序 n=256 全相同最坏输入的正确性与比较/交换/移动计数校验；
- 自定义输入解析：中英文分隔符、非法字符、越界、超量等错误码。
- 新增 `test_player_datasets.c`（成员 E 交付，A 复核纳入）：播放器初始化/重置/回退/调速/文件末尾停止、空指针防守，数据预设可复现性，20+ 种自定义输入边界与错误码，五种算法 × 四种预设 × 多种规模的快照/计数/边界回归。

最近一次运行结果：

```text
build\test_sort.exe             PASS: 1157   FAIL: 0   ALL TESTS PASSED
build\test_player_datasets.exe  PASS: 563    FAIL: 0   ALL TESTS PASSED
合计 1720 条断言通过
```

### 人工验收

- [x] 五种算法均可完成排序，结束状态全部变绿；
- [x] 单步 / 播放 / 暂停 / 调速 / 重置 / 从末尾重播均正常；
- [x] 算法切换、规模调整、预设切换、自定义输入与错误提示正常；
- [x] n=1、n=200、全部相同数组均不崩溃、不越界；
- [x] 中文界面无乱码，双缓冲无闪烁，进度与统计实时一致。

完整验收记录与证据见 [docs/Acceptance_Report.md](docs/Acceptance_Report.md)。

## 文档

| 文档 | 说明 |
|---|---|
| [Project_Requirements_and_Design.md](Project_Requirements_and_Design.md) | 选题、需求分析、系统设计、接口与数据结构、团队分工与验收标准 |
| [AI_Prompts_Log.md](AI_Prompts_Log.md) | 3 次代表性 AI 交互：完整提示词、AI 输出摘要、人工审查与修正 |
| [docs/Acceptance_Report.md](docs/Acceptance_Report.md) | 验收矩阵、测试结果、截图证据与结论 |
| [docs/Git_Workflow.md](docs/Git_Workflow.md) | 分支模型、提交记录、合并冲突演练与复现步骤 |
| [docs/Demo_Script.md](docs/Demo_Script.md) | 可选演示脚本（3 分钟） |
| [docs/Delivery_Checklist.md](docs/Delivery_Checklist.md) | 交付清单、文档规范与评分点自检 |

## Git 协作记录

- 代码托管：[Snow-of-destiny/sort-visual](https://github.com/Snow-of-destiny/sort-visual)
- 主干 `main` 始终保持可编译、可运行；
- 开发期使用 10 个功能/文档分支：`feature/core-engine`（算法核心）、`feature/ui-view`（界面）、`feature/player-datasets`（播放与数据）、`feature/build`（构建）、`feature/tests`（测试）、`feature/core-hardening`（核心加固，PR #3）、`docs/acceptance`（验收）、`docs/feature-proposal`（选题，PR #2）、`docs/review-a` / `docs/review-b`（冲突演练）；全部合并后已清理，清理前的分支名与末次提交哈希保存在 [docs/evidence/branches_final_2026-12-27.txt](docs/evidence/branches_final_2026-12-27.txt)，当前远端仅保留 `main` 与 `v1.0` 标签；
- 已完成 PR #1（核心算法）、PR #2（文档选题）与 PR #3（核心加固，2026-12-27 由 Snow-of-destiny 审核通过后合并）的评审与合并；其余分支按模块拆分提交，可追溯每个文件的演进；
- 开发过程中**实际制造并解决了一次合并冲突**（冲突文件：README.md；解决方式：保留双方信息并统一措辞），冲突现场与合并记录（保留两个父提交）见 [docs/Git_Workflow.md](docs/Git_Workflow.md)；
- 提交信息采用 `type(scope): 摘要` 约定（`feat` / `fix` / `docs` / `test` / `build`）。

> 截至 2026-12-28，`main` 已包含 PR #1/#2/#3、文档与分支清理提交、成员 E 的专项回归测试，以及 R 快捷键与异常状态的代码修订；完整历史以提交记录为准。10 个已合并的功能/文档分支已归档清理，历史与分支快照见 [docs/evidence/branches_final_2026-12-27.txt](docs/evidence/branches_final_2026-12-27.txt)。GitHub 现有 5 名协作者均已加入：A（admin）、B/C/D/E（write），C（`bei-1441`）与 E（`youmos0`）的邀请均已接受（API 核实于 2026-12-28）。

## 团队成员

| 成员 | 立项角色 | 计划职责 |
|---|---|---|
| **A 陈林** | 项目负责人 / Git 管理 / 集成 | 建库与分支策略、PR Review 与合并、冲突演练、主程序组装、README 统稿 |
| **B 原子甲** | 核心算法工程师 | `core/` 五种排序、事件记录器、统计模块与算法测试 |
| **C 李承倍** | UI / 可视化工程师 | Win32 窗口与控件、GDI 双缓冲柱状图、颜色语义与中文界面 |
| **D 贾锐业** | 文档与验收负责人 | 设计文档统稿、`AI_Prompts_Log.md` 汇编、README 校对、验收报告与交付清单 |
| **E 张宇航** | 交互与测试工程师 | 播放状态机、数据集生成、边界用例与回归测试 |

> 说明：团队成员表描述的是立项时的角色与计划分工，不等同于实际提交归属；可核验的 Git 提交身份与评审记录见 [docs/Git_Workflow.md](docs/Git_Workflow.md) 及仓库历史。E 于后续提交的独立专项测试已由 A 复核纳入，见 [docs/Acceptance_Report.md](docs/Acceptance_Report.md) 2.6。

## 许可证

本项目采用 [MIT License](LICENSE) 开源，欢迎学习与教学使用。
