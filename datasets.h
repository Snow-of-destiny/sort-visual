#ifndef DATASETS_H
#define DATASETS_H

#define DATASET_RANDOM 0
#define DATASET_ASC 1
#define DATASET_DESC 2
#define DATASET_EQUAL 3

/* 生成 n 个元素（5–200）的预设数据；seed 固定时结果可复现 */
void generateData(int* arr, int n, int preset, unsigned int seed);

/*
 * 解析自定义输入：支持逗号、中文逗号、空格、分号分隔的正整数。
 * 返回 0 成功；1 输入为空；2 含非法字符；3 数量过多；4 数值越界。
 * 失败时 err 写入中文提示。
 */
int parseCustom(const wchar_t* text, int* out, int maxN, int* outN,
                wchar_t* err, int errCap);

#endif
