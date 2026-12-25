#include <wchar.h>
#include "datasets.h"

static unsigned int g_rng = 1u;

static unsigned int nextRand(void)
{
    /* 线性同余，保证同一 seed 下可复现，且不依赖平台 rand() 实现 */
    g_rng = g_rng * 1103515245u + 12345u;
    return (g_rng >> 16) & 0x7FFFu;
}

void generateData(int* arr, int n, int preset, unsigned int seed)
{
    int i;

    if (arr == 0 || n <= 0) {
        return;
    }

    g_rng = seed != 0u ? seed : 1u;

    if (preset == DATASET_ASC) {
        for (i = 0; i < n; i++) {
            arr[i] = n > 1 ? 5 + i * 94 / (n - 1) : 50;
        }
        return;
    }

    if (preset == DATASET_DESC) {
        for (i = 0; i < n; i++) {
            arr[i] = n > 1 ? 99 - i * 94 / (n - 1) : 50;
        }
        return;
    }

    if (preset == DATASET_EQUAL) {
        for (i = 0; i < n; i++) {
            arr[i] = 42;
        }
        return;
    }

    for (i = 0; i < n; i++) {
        arr[i] = 5 + (int)(nextRand() % 95);
    }
}

static int isSeparator(wchar_t c)
{
    return c == L',' || c == L'\uFF0C' || c == L';' || c == L'\uFF1B' ||
           c == L' ' || c == L'\t' || c == L'\r' || c == L'\n';
}

int parseCustom(const wchar_t* text, int* out, int maxN, int* outN,
                wchar_t* err, int errCap)
{
    int count = 0;
    int i = 0;

    if (err != 0 && errCap > 0) {
        err[0] = 0;
    }

    if (text == 0 || out == 0 || outN == 0) {
        return 2;
    }

    while (text[i] != 0) {
        int value = 0;
        int digits = 0;

        if (isSeparator(text[i])) {
            i++;
            continue;
        }

        while (text[i] >= L'0' && text[i] <= L'9') {
            value = value * 10 + (int)(text[i] - L'0');
            digits++;
            i++;
            if (value > 9999) {
                value = 9999;
            }
        }

        if (digits == 0) {
            if (err != 0 && errCap > 0) {
                _snwprintf(err, (size_t)(errCap - 1),
                           L"输入中含非法字符：%lc，请用逗号或空格分隔正整数", text[i]);
            }
            return 2;
        }

        if (text[i] != 0 && !isSeparator(text[i])) {
            if (err != 0 && errCap > 0) {
                _snwprintf(err, (size_t)(errCap - 1),
                           L"数字之间请用逗号或空格分隔");
            }
            return 2;
        }

        if (value < 1 || value > 999) {
            if (err != 0 && errCap > 0) {
                _snwprintf(err, (size_t)(errCap - 1),
                           L"数值 %d 超出范围（1–999）", value);
            }
            return 4;
        }

        if (count >= maxN) {
            if (err != 0 && errCap > 0) {
                _snwprintf(err, (size_t)(errCap - 1),
                           L"最多支持 %d 个元素", maxN);
            }
            return 3;
        }

        out[count++] = value;
    }

    if (count == 0) {
        if (err != 0 && errCap > 0) {
            _snwprintf(err, (size_t)(errCap - 1), L"请输入至少一个正整数");
        }
        return 1;
    }

    *outN = count;
    return 0;
}
