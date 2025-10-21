#include <stdio.h>
#include <stdlib.h>
#include <time.h>

// 1. 定义存储区间边界的结构体（替代C++的pair<int, int>）
typedef struct {
    int low;
    int high;
} Range;

// 2. 交换函数（C语言无引用，通过指针实现）
void swap(int *a, int *b) {
    int temp = *a;
    *a = *b;
    *b = temp;
}

// 3. 生成随机数组（替代C++的vector，返回动态分配的数组）
int *generateRandomArray(int size) {
    int *arr = (int *)malloc(sizeof(int) * size);
    if (arr == NULL) return NULL; // 内存分配失败检查

    srand((unsigned int)time(NULL));
    for (int i = 0; i < size; ++i) {
        arr[i] = rand() % 100000;
    }
    return arr;
}

// 4. 复制数组（用于生成多个相同的测试数组）
int *copyArray(const int *src, int size) {
    int *dest = (int *)malloc(sizeof(int) * size);
    if (dest == NULL) return NULL;

    for (int i = 0; i < size; ++i) {
        dest[i] = src[i];
    }
    return dest;
}

// 5. 验证数组是否有序
int isSorted(const int *arr, int size) {
    for (int i = 0; i < size - 1; ++i) {
        if (arr[i] > arr[i + 1]) {
            return 0; // 无序返回0
        }
    }
    return 1; // 有序返回1
}

// ==================== 递归版 + 随机取数 ====================
int partitionRandom(int arr[], int low, int high) {
    // 随机数生成器仅初始化一次
    static int isInit = 0;
    if (!isInit) {
        srand((unsigned int)time(NULL));
        isInit = 1;
    }

    // 生成[low, high]范围内的随机索引
    int pivot_idx = low + rand() % (high - low + 1);
    swap(&arr[pivot_idx], &arr[high]);

    // 常规分区逻辑
    int pivot = arr[high];
    int i = low - 1;
    for (int j = low; j < high; ++j) {
        if (arr[j] <= pivot) {
            swap(&arr[++i], &arr[j]);
        }
    }
    swap(&arr[++i], &arr[high]);
    return i;
}

void quickSortRecursiveRandom(int arr[], int low, int high) {
    if (low < high) {
        int pi = partitionRandom(arr, low, high);
        quickSortRecursiveRandom(arr, low, pi - 1);
        quickSortRecursiveRandom(arr, pi + 1, high);
    }
}

void quickSortRecursiveRandom_Start(int arr[], int size) {
    if (size <= 1) return;
    quickSortRecursiveRandom(arr, 0, size - 1);
}

// ==================== 递归版 + 三数取中 ====================
int partitionMedian3(int arr[], int low, int high) {
    int mid = low + (high - low) / 2;

    // 三数取中：排序左、中、右三个位置
    if (arr[low] > arr[mid]) swap(&arr[low], &arr[mid]);
    if (arr[low] > arr[high]) swap(&arr[low], &arr[high]);
    if (arr[mid] > arr[high]) swap(&arr[mid], &arr[high]);

    // 将中位数移到high-1位置作为pivot
    swap(&arr[mid], &arr[high - 1]);
    int pivot = arr[high - 1];

    int i = low;
    int j = high - 1;

    // 双向扫描分区（带边界检查）
    while (1) {
        while (i < high - 1 && arr[++i] < pivot);
        while (j > low && arr[--j] > pivot);
        if (i < j) {
            swap(&arr[i], &arr[j]);
        } else {
            break;
        }
    }

    swap(&arr[i], &arr[high - 1]);
    return i;
}

void quickSortRecursiveMedian3(int arr[], int low, int high) {
    if (low < high) {
        int pi = partitionMedian3(arr, low, high);
        quickSortRecursiveMedian3(arr, low, pi - 1);
        quickSortRecursiveMedian3(arr, pi + 1, high);
    }
}

void quickSortRecursiveMedian3_Start(int arr[], int size) {
    if (size <= 1) return;
    quickSortRecursiveMedian3(arr, 0, size - 1);
}

// ==================== 非递归版 + 随机取数 ====================
void quickSortNonRecursiveRandom(int arr[], int size) {
    if (size <= 1) return;

    // 动态分配栈空间
    Range *stack = (Range *)malloc(sizeof(Range) * size);
    if (stack == NULL) return;
    int top = -1;

    // 初始区间入栈
    stack[++top] = (Range){0, size - 1};

    while (top >= 0) {
        Range curr = stack[top--];
        int low = curr.low;
        int high = curr.high;

        if (low >= high) continue;

        int pi = partitionRandom(arr, low, high);
        // 子区间入栈（先右后左）
        stack[++top] = (Range){pi + 1, high};
        stack[++top] = (Range){low, pi - 1};
    }

    free(stack); // 释放栈内存
}

// ==================== 非递归版 + 三数取中 ====================
void quickSortNonRecursiveMedian3(int arr[], int size) {
    if (size <= 1) return;

    // 动态分配栈空间
    Range *stack = (Range *)malloc(sizeof(Range) * size);
    if (stack == NULL) return;
    int top = -1;

    // 初始区间入栈
    stack[++top] = (Range){0, size - 1};

    while (top >= 0) {
        Range curr = stack[top--];
        int low = curr.low;
        int high = curr.high;

        if (low >= high) continue;

        int pi = partitionMedian3(arr, low, high);
        // 子区间入栈（先右后左）
        stack[++top] = (Range){pi + 1, high};
        stack[++top] = (Range){low, pi - 1};
    }

    free(stack); // 释放栈内存
}

// 主函数：测试四种组合的性能
int main() {
    const int size = 100000;
    printf("测试数据规模: %d 条\n", size);

    // 生成原始随机数组
    int *original = generateRandomArray(size);
    if (original == NULL) {
        printf("内存分配失败！\n");
        return 1;
    }

    // 1. 测试递归版 + 随机取数
    int *arr1 = copyArray(original, size);
    clock_t start = clock();
    quickSortRecursiveRandom_Start(arr1, size);
    clock_t end = clock();
    double time1 = (double)(end - start) / CLOCKS_PER_SEC;
    printf("递归版+随机取数: %.4fs, %s\n", time1, isSorted(arr1, size) ? "排序正确" : "排序错误");
    free(arr1); // 释放数组内存

    // 2. 测试递归版 + 三数取中
    int *arr2 = copyArray(original, size);
    start = clock();
    quickSortRecursiveMedian3_Start(arr2, size);
    end = clock();
    double time2 = (double)(end - start) / CLOCKS_PER_SEC;
    printf("递归版+三数取中: %.4fs, %s\n", time2, isSorted(arr2, size) ? "排序正确" : "排序错误");
    free(arr2);

    // 3. 测试非递归版 + 随机取数
    int *arr3 = copyArray(original, size);
    start = clock();
    quickSortNonRecursiveRandom(arr3, size);
    end = clock();
    double time3 = (double)(end - start) / CLOCKS_PER_SEC;
    printf("非递归版+随机取数: %.4fs, %s\n", time3, isSorted(arr3, size) ? "排序正确" : "排序错误");
    free(arr3);

    // 4. 测试非递归版 + 三数取中
    int *arr4 = copyArray(original, size);
    start = clock();
    quickSortNonRecursiveMedian3(arr4, size);
    end = clock();
    double time4 = (double)(end - start) / CLOCKS_PER_SEC;
    printf("非递归版+三数取中: %.4fs, %s\n", time4, isSorted(arr4, size) ? "排序正确" : "排序错误");
    free(arr4);

    // 释放原始数组内存
    free(original);
    return 0;
}