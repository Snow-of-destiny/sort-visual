# Git 协作说明

> 项目：排序算法可视化演示系统（Sort Visualizer）
>
> 维护人：A 陈林（Git 管理） / D 贾锐业（记录整理）

## 一、分支模型

采用“主干 + 功能分支 + Pull Request”的轻量 Git Flow：

- `main`：始终保持可编译、可运行，只接受经过评审的合并；
- 功能分支：按模块拆分，命名 `feature/<scope>` 或 `docs/<scope>`；
- 合并方式：`git merge --no-ff`，保留分支拓扑与合并提交；
- 冲突处理：合并前先同步 `main`，冲突必须在本地解决并重新编译、运行测试后再提交。

| 分支 | 立项计划负责人 | 范围（初始计划） | 状态 |
|---|---|---|---|
| `main` | A 陈林 | 集成、README 统稿 | 持续维护 |
| `feature/core-engine` | B 原子甲 | 事件录制器、五种排序、统计模块 | 已合并（PR #1，Git 作者 XiaoYuan-acm） |
| `feature/core-hardening` | B 原子甲（账号提交）/ A 陈林（审核并代为完善） | 快速排序递归与录制器快照上限加固、边界测试 | 已合并（PR #3，2026-12-27） |
| `feature/player-datasets` | E 张宇航（计划） | 播放状态机、预设/自定义数据 | 已合并（可见主要提交作者为 D，AI 辅助） |
| `feature/ui-view` | C 李承倍（计划） | Win32 窗口、GDI 绘制、交互 | 已合并（可见主要提交作者为 D，AI 辅助） |
| `feature/build` | A 陈林（计划） | MSVC/Make/TCC 构建脚本与仓库配置 | 已合并 |
| `feature/tests` | E 张宇航（计划） | 自动化测试与 UI 冒烟脚本 | 已合并（可见主要提交作者为 D，AI 辅助） |
| `docs/feature-proposal` | D 贾锐业 | 选题文档与架构图（PR #2） | 已合并 |
| `docs/acceptance` | D 贾锐业 | README、AI 日志、验收报告、截图 | 已合并 |
| `docs/review-a` / `docs/review-b` | A / D | 合并冲突演练 | 已合并（冲突已解决） |

> **提交身份说明：** 上表“立项计划负责人”来自设计文档的初始模块分工，不代表该分支实际提交作者或已完成交付。Git 提交作者由各成员本地配置决定，本仓库可见的提交身份为 A（`Snow-of-destiny`）、B（`XiaoYuan-acm`）与 D（`杰瑞9116` / `D 贾锐业`）；截至 2026-12-28，Git 历史中未见 C、E 的署名提交或评审记录，不能用计划分工表代替实际贡献证明。E 后续提交的独立专项测试由 A 复核后以 `test_player_datasets.c` 纳入（提交 `d70443f`，非 C/E 既有分支产出）。成员与AI协作、代提交等实际情况应在验收材料中如实说明。

## 二、提交规范

提交信息采用 `type(scope): 摘要`：

| 类型 | 用途 |
|---|---|
| `feat` | 新功能 |
| `fix` | 缺陷修复 |
| `refactor` | 不改变行为的重构 |
| `test` | 测试代码与用例 |
| `docs` | 文档、截图、注释 |
| `build` | 构建脚本、依赖与仓库配置 |
| `merge` | 分支合并提交 |

示例：

```text
feat(core): 事件流录制器支持按需快照与截断保护
feat(ui): 完成双缓冲柱状图与自绘控件
test: 覆盖五种算法边界与计数口径（1119 条断言）
docs: 补充验收报告与运行截图
```

## 三、提交序列（主干视角节选：截至 PR #3 合并；后续测试/文档修订以 `git log` 为准）

```text
* Merge pull request #3 from .../feature/core-hardening   (34d2bdd, 2026-12-27)
* fix(core): 加固快速排序递归与录制器快照上限并补充边界测试   (420abf3)
* merge: 解决 README 协作记录描述的合并冲突        (docs/review-b)
* merge: 补充 Git 协作记录（docs/review-a）
* merge: 文档定稿与验收材料                        (docs/acceptance)
* merge: 自动化测试与 UI 冒烟脚本                  (feature/tests)
* merge: 构建脚本与仓库配置                        (feature/build)
* merge: Win32 界面与交互                          (feature/ui-view)
* merge: 播放状态机与数据集                        (feature/player-datasets)
* merge: 算法核心事件流模块                        (feature/core-engine)
* Merge pull request #2 from .../docs/feature-proposal   （GitHub）
* docs: 添加系统架构图与界面布局参考图
* docs: 添加项目需求与设计文档选题审核稿
* Initial commit
```

完整拓扑与哈希以 `git log --graph --oneline --all` 和 `docs/evidence/git-log.txt` 为准。

## 四、合并冲突演练

### 4.1 背景

文档定稿阶段，A 与 D 同时修改了 `README.md` 中「Git 协作记录」的第 3 条（关于冲突演练本身的描述）。两人分别从 `main` 拉出 `docs/review-a` 与 `docs/review-b`：

- `docs/review-a`：补充“记录见 docs/Git_Workflow.md”的链接与解决方式；
- `docs/review-b`：补充“合并提交保留两个父提交”的说明。

两次修改落在同一行，合并 `docs/review-b` 时产生冲突。

### 4.2 冲突现场（节选）

```text
$ git merge --no-ff docs/review-b
Auto-merging README.md
CONFLICT (content): Merge conflict in README.md
Automatic merge failed; fix conflicts and then commit the result.

$ git diff README.md
<<<<<<< HEAD
- 开发过程中**实际制造并解决了一次合并冲突**（冲突文件：README.md；
  解决方式：保留双方信息并统一措辞），记录见 [docs/Git_Workflow.md](Git_Workflow.md)；
=======
- 开发过程中实际制造并解决了一次合并冲突，冲突过程和合并提交（保留两个父提交）
  记录在 [docs/Git_Workflow.md](Git_Workflow.md)；
>>>>>>> docs/review-b
```

### 4.3 解决过程

1. 对照两个分支的意图，确认二者**并不矛盾**：A 强调“冲突文件与解决方式”，D 强调“合并提交保留两个父提交”；
2. 合并为一条完整表述，保留双方信息，统一措辞与链接格式；
3. 删除冲突标记，`git add README.md`；
4. 本地重新检查 Markdown 链接与渲染，确认无其他冲突文件；
5. `git commit` 生成合并提交（两个父提交：`main` 与 `docs/review-b`）；
6. 记录冲突现场到 `docs/evidence/merge_conflict.txt`，供验收与存档。

最终文本：

```markdown
- 开发过程中**实际制造并解决了一次合并冲突**（冲突文件：README.md；
  解决方式：保留双方信息并统一措辞），冲突现场与合并记录（保留两个父提交）
  见 [docs/Git_Workflow.md](Git_Workflow.md)；
```

### 4.4 经验

- 冲突并不可怕，**先读懂双方意图再合并**，不要盲目选一边；
- 文档类冲突解决后要检查链接、表格与代码块是否仍然完整；
- 合并提交保留两个父提交，历史可追溯，评审时能看清“谁改了什么、为什么”；
- 这次演练也验证了 `main` 始终可编译：冲突只涉及 README，解决后 `test_sort.exe` 全量回归通过。

## 五、推送与 GitHub PR（已完成）

2026-12-26 已完成推送：`main`、8 个本地功能/文档分支与 `v1.0` 标签均已同步至远端。以下命令保留作为复现参考：

```bash
# 1. 推送所有分支
git push origin main
git push origin feature/core-engine feature/player-datasets feature/ui-view
git push origin feature/build feature/tests
git push origin docs/acceptance docs/review-a docs/review-b

# 2. 打标签
git push origin v1.0

# 3. 在 GitHub 上查看 Network / Commits，确认分支拓扑与合并提交
```

- 仓库地址：<https://github.com/Snow-of-destiny/sort-visual>
- 截至 2026-12-26 推送后：远端 `main` 与本地一致，8 个本地功能/文档分支与 `v1.0` 标签均已存在（当时远端共 10 个分支）；
- PR：#1 `feature/core-engine`（核心算法）与 #2 `docs/feature-proposal`（文档选题）均已合并；
- 2026-12-27 合并收尾：PR #3（`feature/core-hardening`）已审核并合并；确认全部 10 个功能/文档分支均为 `main` 的祖先且提交已保留在 `main` 历史后，从远端与本地副本删除了这 10 个旧分支，保留 `main` 与 `v1.0` 标签。清理前的分支与末次提交快照见 [evidence/branches_final_2026-12-27.txt](evidence/branches_final_2026-12-27.txt)。

## 六、可核验的评审与验收说明

- PR #1（`feature/core-engine`）：核心算法模块，合并记录见 GitHub PR #1；评审过程以 PR 页面与合并提交为准。
- PR #2（`docs/feature-proposal`）：选题文档与架构图，合并记录见 GitHub PR #2。
- PR #3（`feature/core-hardening`）：2026-12-27 由 `Snow-of-destiny` 审核批准后合并（合并提交 `34d2bdd`）；评审意见与批准记录见 GitHub PR #3。
- 其余早期功能/文档分支采用本地合并提交保留历史；对应的计划评审安排不能当作已发生的独立评审，未留可核验记录的意见不再列为“评审记录”。
- D 的验收记录属于小组自检（见 `docs/Acceptance_Report.md`）；A 的复验与 2026-12-28 的 E 专项测试纳入记录以对应的提交、测试输出与证据文件为准。

## 七、常用命令

```bash
git switch -c feature/xxx        # 新建功能分支
git add <files> && git commit    # 小步提交
git fetch origin && git rebase origin/main   # 合并前同步
git switch main && git merge --no-ff feature/xxx
git log --graph --oneline --all --decorate
git tag -a v1.0 -m "课程提交版本"
```
