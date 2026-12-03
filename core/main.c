#include <stdio.h>
#include <stdlib.h> 
#include <time.h> 
#include <string.h>  

#include "sort.h"
#include "recorder.h"
#include "metrics.h"


void print_array(int arr[], int n) 
{
    for (int i = 0; i < n; i++) printf("%d ", arr[i]);
    printf("\n");
}


void test_all_algorithms(int init_arr[], int n, const char* case_name) 
{
    printf("\n========== 测试用例: %s ==========\n", case_name);
    printf("原始数据: "); print_array(init_arr, n);

    int arr[10]; 
    Metric met;
    StepRecord* rec = createRecord(n);

    // 1.冒泡排序
    memcpy(arr, init_arr, n * sizeof(int));
    bubbleSort(arr, n, rec, &met);
    printf(" [冒泡] "); print_array(arr, n);
    printf("        比较:%d 交换:%d\n", met.cmp_count, met.swap_count);

    // 2. 选择排序
    memcpy(arr, init_arr, n * sizeof(int));
    selectSort(arr, n, rec, &met);
    printf(" [选择] "); print_array(arr, n);
    printf("        比较:%d 交换:%d\n", met.cmp_count, met.swap_count);

    // 3. 插入排序
    memcpy(arr, init_arr, n * sizeof(int));
    insertSort(arr, n, rec, &met);
    printf(" [插入] "); print_array(arr, n);
    printf("        比较:%d 交换:%d\n", met.cmp_count, met.swap_count);

    // 4. 快速排序
    memcpy(arr, init_arr, n * sizeof(int));
    quickSort(arr, n, rec, &met);
    printf(" [快排] "); print_array(arr, n);
    printf("        比较:%d 交换:%d\n", met.cmp_count, met.swap_count);

    // 5. 归并排序
    memcpy(arr, init_arr, n * sizeof(int));
    mergeSort(arr, n, rec, &met);
    printf(" [归并] "); print_array(arr, n);
    printf("        比较:%d 交换:%d\n", met.cmp_count, met.swap_count);

    freeRecord(rec);
}

int main(void) {

    int case1[] = {5, 2, 9, 1, 5, 6}; // 正常乱序+有重复
    int case2[] = {1, 2, 3, 4, 5, 6}; // 已经排好序 (最好情况)
    int case3[] = {6, 5, 4, 3, 2, 1}; // 完全逆序 (最坏情况)
    int case4[] = {7, 7, 7, 7, 7, 7}; // 全部相同

   // 分别跑一遍测试
    test_all_algorithms(case1, 6, "正常乱序且含重复");
    test_all_algorithms(case2, 6, "已经有序");
    test_all_algorithms(case3, 6, "完全逆序");
    test_all_algorithms(case4, 6, "全部数字相同");

    printf("\n测试结束！\n");


    
   // 测试的数据量规模
    int sizes[] = {10, 100, 1000, 2000};
    int num_tests = sizeof(sizes) / sizeof(sizes[0]);

    printf("\n======================================================\n");
    printf("               排序算法复杂度实测 (性能对比)           \n");
    printf("======================================================\n");

    for (int t = 0; t < num_tests; t++) 
    {
        int n = sizes[t];
        printf("------------------- 【数据量 N = %d】 -------------------\n", n);

        // 给 5 个算法分别申请独立的内存空间
        int* arr_bubble = (int*)malloc(n * sizeof(int));
        int* arr_select = (int*)malloc(n * sizeof(int));
        int* arr_insert = (int*)malloc(n * sizeof(int));
        int* arr_quick  = (int*)malloc(n * sizeof(int));
        int* arr_merge  = (int*)malloc(n * sizeof(int));

        // 生成随机数据（保证 5 个数组的数据完全一样，才公平）
        srand(42); // 固定种子，保证每次跑的数据一样
        for (int i = 0; i < n; i++) {
            int val = rand() % 10000; // 生成 0-9999 的随机数
            arr_bubble[i] = val;
            arr_select[i] = val;
            arr_insert[i] = val;
            arr_quick[i]  = val;
            arr_merge[i]  = val;
        }

        // ================== 1. 冒泡排序 ==================
        Metric met_bubble;
        StepRecord* rec_bubble = createRecord(n);
        bubbleSort(arr_bubble, n, rec_bubble, &met_bubble);
        printf(" [冒泡排序] 比较次数: %-10d 交换次数: %-10d\n", met_bubble.cmp_count, met_bubble.swap_count);
        freeRecord(rec_bubble);

        // ================== 2. 选择排序 ==================
        Metric met_select;
        StepRecord* rec_select = createRecord(n);
        selectSort(arr_select, n, rec_select, &met_select);
        printf(" [选择排序] 比较次数: %-10d 交换次数: %-10d\n", met_select.cmp_count, met_select.swap_count);
        freeRecord(rec_select);

        // ================== 3. 插入排序 ==================
        Metric met_insert;
        StepRecord* rec_insert = createRecord(n);
        insertSort(arr_insert, n, rec_insert, &met_insert);
        printf(" [插入排序] 比较次数: %-10d 交换次数: %-10d\n", met_insert.cmp_count, met_insert.swap_count);
        freeRecord(rec_insert);

        // ================== 4. 快速排序 ==================
        Metric met_quick;
        StepRecord* rec_quick = createRecord(n);
        quickSort(arr_quick, n, rec_quick, &met_quick);
        printf(" [快速排序] 比较次数: %-10d 交换次数: %-10d\n", met_quick.cmp_count, met_quick.swap_count);
        freeRecord(rec_quick);

        // ================== 5. 归并排序 ==================
        Metric met_merge;
        StepRecord* rec_merge = createRecord(n);
        mergeSort(arr_merge, n, rec_merge, &met_merge);
        printf(" [归并排序] 比较次数: %-10d 交换次数: %-10d\n", met_merge.cmp_count, met_merge.swap_count);
        freeRecord(rec_merge);

        // 释放大数组内存
        free(arr_bubble);
        free(arr_select);
        free(arr_insert);
        free(arr_quick);
        free(arr_merge);
        printf("\n");
    }
    return 0;
}