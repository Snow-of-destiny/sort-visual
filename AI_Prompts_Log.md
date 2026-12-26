# AI Prompts Log

> 项目：排序算法可视化演示系统（Sort Visualizer）
>
> 记录人：D 贾锐业（文档与验收） · 汇总自 B/C/E 的开发记录
>
> 说明：本项目采用 Vibe Coding 方式开发。以下 3 次交互是**真实开发过程的代表性片段**：保留完整提示词、AI 输出要点与实际代码，并如实记录人工审查发现的问题和修正过程。AI 输出仅作参考，最终代码均经过人工编译、运行与测试验证。

## 交互总览

| 编号 | 主题 | 参与者 | 核心问题 | 人工修正量 |
|---|---|---|---|---|
| 1 | 排序过程的事件流与快照设计 | B 原子甲 + AI | 每步保存完整数组导致内存与性能不可控 | 重构录制器接口，快照仅在数据变化时保存 |
| 2 | 快速排序的分区实现与比较计数 | B 原子甲 + E 张宇航 + AI | Hoare 分区在全相同数组上比较计数为 0，不符合验收口径 | 改为中间元素基准 + Lomuto 分区，补充回归测试 |
| 3 | Win32 双缓冲与定时器动画 | C 李承倍 + AI | 直接绘制导致闪烁，播放/暂停状态机混乱 | 引入内存 DC + BitBlt，定时器随状态重建 |

---

## 交互 1：排序过程的事件流与快照设计

### 1.1 背景

可视化需要支持“回退到任意一步”。最初的想法是让每个算法在每一步都保存一份完整数组，UI 直接按下标取用。但归并排序在 20 个元素时就会产生 150+ 步，200 个元素时可能上千步；如果每一步都复制数组，内存和拷贝开销都不可控。因此请 AI 帮忙设计录制层。

### 1.2 提示词（原文）

```text
你在为一个 C11 + Win32 的排序可视化程序设计“过程录制模块”。约束：

1. 五种排序算法（冒泡、选择、插入、快速、归并）共用同一套录制接口；
2. 每一步要能还原当时的数组内容，供 UI 画柱状图；
3. 元素规模最大 200，事件可能上万条，不能每一步都复制整个数组；
4. 事件需要携带类型（比较/交换/覆盖/基准/标记有序/完成）、下标、值、
   基准值以及一句中文说明，UI 直接显示，不再自己拼文案；
5. 只使用标准 C 与 windows.h，不引入第三方库。

请给出：
- StepEvent / StepRecord 的结构体定义；
- 快照与事件的存储策略（何时复制、如何关联）；
- 创建、追加事件、按步骤取快照、释放的完整接口；
- 说明最坏情况的内存上限和截断保护方案。
```

### 1.3 AI 输出（节选）

AI 第一版给出的核心结构如下（**有问题的版本**）：

```c
typedef struct {
    int **steps;       // 每一步保存的数组快照
    int step_cnt;
    int step_cap;
    int arr_len;

    StepEvent *events;
    int event_cnt;
    int event_cap;
} StepRecord;

StepRecord* createRecord(int len);
void saveStep(StepRecord* rec, int* arr);              // 每个事件后都调用
void recordEvent(StepRecord* rec, EventKind kind, int i, int j, int pivot);
```

AI 的建议是“事件与快照一一对应”：每次 `recordEvent` 之前先 `saveStep`，UI 通过 `steps[cur]` 取数组。文字说明由 UI 根据 kind 和下标拼接。

### 1.4 人工审查发现的问题

1. **快照冗余**：比较事件不改变数组，却保存了一份完全相同的快照。归并排序中“写回”与“比较”交替出现，重复快照占比超过一半。
2. **内存不可控**：200 个元素 × 4 字节 × 上千步，单次演示可达数 MB；再加上事件本身，堆碎片明显。
3. **文案耦合**：UI 只拿到 kind 和下标，无法表达“10 小于基准值，交换 a[2]=46 与 a[6]=10”这类带值的句子；如果 UI 自己拼，算法语义会泄漏到界面层。
4. **没有截断保护**：极端输入下事件数组无限增长，可能拖垮程序。

### 1.5 人工修正

由 B 重写录制器，C 同步调整 UI 取数方式，最终版本（`core/recorder.h/.c`）：

```c
typedef enum {
    EV_INIT = 0, EV_COMPARE, EV_SWAP, EV_OVERWRITE,
    EV_PIVOT, EV_MARK_SORTED, EV_DONE
} EventKind;

typedef struct {
    EventKind kind;
    int i, j;
    int value;
    int pivot;
    int snap;              /* 指向最近一次快照，避免每步复制 */
    wchar_t note[120];     /* 算法层生成的中文说明 */
} StepEvent;

typedef struct {
    StepEvent* events;
    int event_cnt, event_cap;
    int** snaps;
    int snap_cnt, snap_cap;
    int n;
    int truncated;
} StepRecord;
```

关键改动：

- **只在数组真正变化时保存快照**（交换、覆盖、初始载入、完成），比较/基准/标记有序只追加事件，并复用最近快照下标 `snap`；
- 把中文说明 `note` 放到算法层生成，UI 只负责显示；
- 设置 `REC_MAX_EVENTS = 200000` 与 `REC_MAX_ITEMS = 256` 双重上限，越界置 `truncated` 标志，UI 显示“步骤过多，录制已截断”；
- 提供 `recSnapshotAt(rec, index)`，内部按 `events[index].snap` O(1) 定位快照。

### 1.6 验证

- `tests/test_sort.c` 中增加录制器一致性用例：遍历每个事件，校验 `snap` 下标合法、快照内容与事件语义一致；
- n=200 快速排序实测录制 2611 个事件，内存占用稳定在 10 MB 以内，播放流畅；
- 200 个元素、全相同数据下未触发截断；人为构造超长事件时 UI 正确显示截断提示。

---

## 交互 2：快速排序的分区实现与比较计数

### 2.1 背景

验收标准中有一条：“全相同数组下快速排序的比较计数不为 0”。这一条来自课堂讨论：如果实现把“与基准相等”视为无需比较，就会在全部元素相同的数组上产生 0 次比较，既不符合计数口径，也无法在动画中体现过程。B 在实现快速排序时请 AI 生成 Lomuto 分区代码。

### 2.2 提示词（原文）

```text
用 C11 实现快速排序，要求：

1. 函数签名 void quickSort(int* a, int n, StepRecord* rec, Metric* m)，
   每次比较、交换都要通过 emit(...) 记录事件，并给出中文说明；
2. 基准值取“中间位置的元素”，避免有序数组退化；
3. 不允许递归深度过大，n <= 200；
4. 统计口径：每个元素与基准值比较一次就计 1 次比较，相等也要比较；
5. 排序完成后所有元素都有序，并且最后一个事件是 EV_DONE；
6. 额外给出全相同数组时的比较次数推导。

请输出完整代码，并在注释里说明分区过程。
```

### 2.3 AI 输出（节选）

AI 第一版采用了 Hoare 双指针分区，核心片段：

```c
static int partition(int* a, int lo, int hi, StepRecord* rec, Metric* m)
{
    int pivot = a[(lo + hi) / 2];
    int i = lo - 1, j = hi + 1;
    for (;;) {
        do { i++; } while (a[i] < pivot);   // 与 pivot 相等时不会停下
        do { j--; } while (a[j] > pivot);
        if (i >= j) return j;
        swap(a, i, j, rec, m);
    }
}
```

AI 的说明是“Hoare 分区交换次数更少，且天然处理重复元素”。

### 2.4 人工审查发现的问题

1. **比较计数缺失**：`a[i] < pivot` 写在 do-while 条件里，没有为每次比较调用 `emit` 计数，导致统计面板的比较次数偏小；全相同数组时，i 和 j 会一路相遇，比较次数接近 0，直接违反验收标准。
2. **基准值位置不稳定**：Hoare 分区返回的 j 不一定是基准值的最终位置，UI 无法准确地把“基准已就位”画成绿色，也无法逐轮展示“左小右大”。
3. **递归边界**：`quickSort(lo, j)` 与 `quickSort(j+1, hi)` 在重复元素较多时可能划分不均衡。

### 2.5 人工修正

由 B 改为“中间元素移到右端 + Lomuto 单指针分区”，并在每次比较处显式 emit。实际实现（`core/sort.c`，节选）：

```c
mid = left + (right - left) / 2;
pivotValue = arr[mid];

if (mid != right) {
    int a = arr[mid], b = arr[right];
    swapValue(&arr[mid], &arr[right]);
    met->swap_count++;
    met->move_count += 2;
    takeShot(rec, arr);
    emit(rec, EV_SWAP, mid, right, a, -1,
         L"选取中间元素 a[%d]=%d 为基准，移到区间末尾", mid, a);
}

emit(rec, EV_PIVOT, right, -1, pivotValue, right,
     L"以 a[%d]=%d 作为基准值 pivot", right, pivotValue);

i = left - 1;
for (j = left; j < right; j++) {
    met->cmp_count++;
    emit(rec, EV_COMPARE, j, right, arr[j], -1,
         L"比较 a[%d]=%d 与基准值 %d", j, arr[j], pivotValue);

    if (arr[j] < pivotValue) {
        i++;
        if (i != j) {
            int a = arr[i], b = arr[j];
            swapValue(&arr[i], &arr[j]);
            met->swap_count++;
            met->move_count += 2;
            takeShot(rec, arr);
            emit(rec, EV_SWAP, i, j, a, -1,
                 L"%d 小于基准值，交换 a[%d]=%d 与 a[%d]=%d", b, i, a, j, b);
        }
    }
}
```

每个比较都计入 `cmp_count`（包括相等的情况）；交换前先保存两个旧值，保证中文说明里的数值与动画显示一致。

同时：

- 增加专项断言：全相同数组 `cmp_count > 0`，且排序结果正确；
- 增加“基准值最终位置”事件，UI 据此把 pivot 染成紫色、已就位区间染成绿色；
- 为每个交换生成带数值的中文说明，方便课堂讲解。

### 2.6 验证

- `test_sort.exe` 中快速排序在 5 种数据形态 × 6 种规模下全部通过；
- 全相同数组（n=20）比较次数为 190（每轮 n−1 次），大于 0；
- 随机数组的递归深度不超过 log₂n + 常数，n=200 无栈溢出。

---

## 交互 3：Win32 双缓冲与定时器动画

### 3.1 背景

C 负责界面。第一版直接在 `WM_PAINT` 里用 `FillRect`/`DrawText` 逐根画柱子，每次定时器触发 `InvalidateRect(hwnd, NULL, TRUE)`。实际运行时柱状图明显闪烁，窗口拖动时还会出现黑边。于是请 AI 给出修复方案。

### 3.2 提示词（原文）

```text
我的 Win32 程序（C11 + GDI）在 WM_TIMER 里每 90ms 重绘一次柱状图，
每次 InvalidateRect(..., TRUE)，WM_PAINT 中直接画几十个矩形和文字，
结果闪烁严重，拖动窗口时有黑边。请给出完整的双缓冲改造方案：

1. 内存 DC + 兼容位图，BitBlt 一次性贴到窗口；
2. 正确处理 WM_ERASEBKGND；
3. 定时器在播放/暂停/调速/重播时如何启停，避免出现多个定时器；
4. 不要使用线程，全部在 UI 线程完成；
5. 给出 WM_PAINT、WM_TIMER 的关键代码。
```

### 3.3 AI 输出（节选）

AI 给出了标准的双缓冲框架：

```c
case WM_PAINT: {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    RECT rc; GetClientRect(hwnd, &rc);
    HDC mem = CreateCompatibleDC(hdc);
    HBITMAP bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
    HGDIOBJ old = SelectObject(mem, bmp);

    renderApp(mem, &g_app, rc.right, rc.bottom);

    BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
    SelectObject(mem, old);
    DeleteObject(bmp);
    DeleteDC(mem);
    EndPaint(hwnd, &ps);
    return 0;
}
case WM_ERASEBKGND:
    return 1;
case WM_TIMER:
    if (wParam == TIMER_PLAY && g_app.player.playing) {
        if (playerNext(&g_app.player)) { computeState(&g_app); InvalidateRect(hwnd, 0, FALSE); }
        else stopPlay(&g_app);
    }
    return 0;
```

AI 同时提醒：定时器回调里不要阻塞，速度切换应先 `KillTimer` 再 `SetTimer`。

### 3.4 人工审查发现的问题

1. **首次绘制黑边**：`WM_ERASEBKGND` 返回 1 后，窗口初次显示时没有背景，需要保证 `renderApp` 每次覆盖整个客户区（我们的卡片布局留白均填底色，已满足）。
2. **定时器叠加**：AI 的示例在“播放”按钮里直接 `SetTimer`，但没有在速度切换、重置、算法切换时清理旧定时器，快速连点会叠加多个定时器，播放速度成倍加快。
3. **暂停后重播**：`playerNext` 返回 0 时仅停止定时器，没有把 `playing` 置 0，按钮文字仍显示“暂停”。
4. **DPI 模糊**：在 200% 缩放的屏幕上窗口被系统拉伸，文字发虚；需要声明 DPI 感知并固定客户区尺寸。

### 3.5 人工修正

- 所有定时器操作收敛到 `startPlayTimer` / `stopPlay` 两个函数：

```c
static void startPlayTimer(App* app)
{
    KillTimer(app->hwnd, TIMER_PLAY);
    if (app->player.playing) {
        SetTimer(app->hwnd, TIMER_PLAY, (UINT)playerTimerMs(&app->player), 0);
    }
}

static void stopPlay(App* app)
{
    app->player.playing = 0;
    KillTimer(app->hwnd, TIMER_PLAY);
}
```

- 播放到末尾时 `stopPlay` 同时复位状态；再次点击播放从第 1 步重播；
- 速度切换、算法切换、重新载入均先 `stopPlay`；
- 在 `WinMain` 中动态加载 `SetProcessDPIAware`（兼容旧系统），客户区固定 1280×800 并居中；
- 保留 `WM_ERASEBKGND` 返回 1，配合全量重绘消除黑边。

### 3.6 验证

- 自动播放 3 分钟无闪烁、无 GDI 对象泄漏（任务管理器 GDI 对象数稳定）；
- 连续快速点击“快/中/慢”与“播放/暂停” 50 次，进度增速正常，无定时器叠加；
- 200% DPI 缩放下截图文字清晰（由 `tools/capture.ps1` 抓取验证）；
- 播放结束后按钮恢复“自动播放”，再次点击可从头演示。

---

## 附：AI 使用原则（小组共识）

1. **先定接口，再让 AI 写实现**：头文件、数据结构、事件语义由人确定，AI 只填充函数体；
2. **一次只生成一个模块**，生成后立即编译，报错原文回灌，不积压；
3. **AI 生成的每一行统计代码都要有测试兜底**，尤其是比较/交换/移动的计数口径；
4. **UI 文案不交给 UI 层拼**，由算法层通过 `note` 输出，保证“所见即所发生”；
5. 所有 AI 输出均视为初稿，合并前必须通过 `test_sort.exe` 与人工界面验收。
