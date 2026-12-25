# 文档配图

## 设计图

- `architecture.png`：系统架构图（模块划分与数据流）
- `reference_ui.png`：界面布局参考图（设计阶段高保真稿）

## 运行截图（Windows 10/11，1280×800 客户区）

| 文件 | 内容 |
|---|---|
| `screenshot_main.png` | 主界面：快速排序单步调试，比较/交换/基准/有序颜色语义 |
| `screenshot_menu.png` | 算法下拉菜单展开，可切换五种排序算法 |
| `screenshot_merge.png` | 归并排序执行中：左右段比较，统计与日志同步更新 |
| `screenshot_done.png` | 排序完成：全部柱体变绿，比较/交换/移动次数汇总 |
| `screenshot_validation.png` | 自定义输入非法字符时的中文错误提示 |
| `screenshot_200.png` | 200 个元素的压力测试（录制 2611 个事件） |

> 截图由 `tools/capture.ps1` 对真实运行窗口抓取（DPI 感知 + PrintWindow），未做后期合成。
