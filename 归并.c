#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <omp.h>  // 引入OpenMP头文件

#define DATA_SIZE 100000000  // 1亿个数据
#define THRESHOLD 10000      // 调大阈值（减少小任务，降低线程开销）
#define MIN_MERGE 32         // 小规模子数组用插入排序优化

// 插入排序（优化小规模数据）
void insertionSort(int arr[], int left, int right) {
    for (int i = left + 1; i <= right; i++) {
        int key = arr[i];
        int j = i - 1;
        while (j >= left && arr[j] > key) {
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }
}

// 合并两个已排序子数组（优化内存复制）
void merge(int arr[], int left, int mid, int right, int temp[]) {
    int len1 = mid - left + 1;
    int len2 = right - mid;

    // 仅复制必要的子数组到临时空间（减少内存操作）
    for (int i = 0; i < len1; i++) temp[i] = arr[left + i];
    for (int i = 0; i < len2; i++) temp[len1 + i] = arr[mid + 1 + i];

    // 合并回原数组
    int i = 0, j = 0, k = left;
    while (i < len1 && j < len2) {
        arr[k++] = (temp[i] <= temp[j]) ? temp[i++] : temp[j++];
    }
    while (i < len1) arr[k++] = temp[i++];
    while (j < len2) arr[k++] = temp[j++];
}

// 并行归并排序（递归函数）
void mergeSortParallel(int arr[], int left, int right, int temp[]) {
    // 子数组过小：用插入排序（比归并+并行更高效）
    if (right - left + 1 <= MIN_MERGE) {
        insertionSort(arr, left, right);
        return;
    }

    // 子数组中等大小：仅串行归并（避免线程开销）
    if (right - left < THRESHOLD) {
        int mid = left + (right - left) / 2;
        mergeSortParallel(arr, left, mid, temp);
        mergeSortParallel(arr, mid + 1, right, temp);
        merge(arr, left, mid, right, temp);
    } else {
        // 大数组：并行处理左右子数组
        int mid = left + (right - left) / 2;

        // OpenMP任务并行：左右子数组排序交给不同线程
#pragma omp task shared(arr, temp)
        mergeSortParallel(arr, left, mid, temp);

#pragma omp task shared(arr, temp)
        mergeSortParallel(arr, mid + 1, right, temp);

#pragma omp taskwait  // 等待子任务完成后合并
        merge(arr, left, mid, right, temp);
    }
}

// 归并排序对外接口（初始化并行环境）
void mergeSortWrapper(int arr[], int size) {
    // 分配临时数组（堆内存，避免栈溢出）
    int *temp = (int *)malloc(size * sizeof(int));
    if (temp == NULL) {
        printf("临时数组内存分配失败！需要约400MB内存\n");
        return;
    }

    // 创建并行区域（线程池），仅单线程启动递归
#pragma omp parallel
    {
#pragma omp single
        mergeSortParallel(arr, 0, size - 1, temp);
    }

    free(temp);
}

// 生成1亿个随机数（堆内存分配）
int *generateRandomArray(int size) {
    int *arr = (int *)malloc(size * sizeof(int));
    if (arr == NULL) {
        printf("数组内存分配失败！需要约400MB内存\n");
        exit(EXIT_FAILURE);
    }

    // 并行生成随机数（加速数据准备）
#pragma omp parallel
    {
        // 每个线程用不同种子，避免随机数重复
        unsigned int seed = time(NULL) ^ omp_get_thread_num();
#pragma omp for
        for (int i = 0; i < size; i++) {
            arr[i] = rand_r(&seed) % 1000000000;  // 0~999,999,999
        }
    }
    return arr;
}

int main() {
    // 生成1亿个随机数（堆内存存储）
    int *arr = generateRandomArray(DATA_SIZE);
    if (arr == NULL) return 1;

    // 记录排序时间（OpenMP高精度计时）
    double start_time = omp_get_wtime();
    mergeSortWrapper(arr, DATA_SIZE);
    double end_time = omp_get_wtime();

    // 输出结果
    printf("OpenMP并行归并排序（%d个数据）耗时: %.2f 秒\n",
           DATA_SIZE, end_time - start_time);
    printf("排序完成\n");

    // 释放内存
    free(arr);
    return 0;
}