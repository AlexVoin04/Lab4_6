#if defined(_MSC_VER) && !defined(_CRT_SECURE_NO_WARNINGS)
#define _CRT_SECURE_NO_WARNINGS
#endif
#ifdef _MSC_VER
#pragma execution_character_set("utf-8")
#endif

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>

static UINT original_output_cp;

static void restore_console_output_cp(void)
{
    fflush(stdout);
    SetConsoleOutputCP(original_output_cp);
}
#endif

int is_sorted(const int* a, int n)
{
    for (int i = 1; i < n; ++i) {
        if (a[i - 1] > a[i]) {
            return 0;
        }
    }
    return 1;
}

static void swap(int* left, int* right)
{
    int temp = *left;
    *left = *right;
    *right = temp;
}

static long long selection_sort(int* a, int n)
{
    long long comparisons = 0;

    for (int i = 0; i < n - 1; ++i) {
        int min_index = i;
        for (int j = i + 1; j < n; ++j) {
            ++comparisons;
            if (a[j] < a[min_index]) {
                min_index = j;
            }
        }
        if (min_index != i) {
            swap(&a[i], &a[min_index]);
        }
    }
    return comparisons;
}

/* Задача 2. Сортируем части, затем сливаем их за один проход по выходу. */
static long long single_merge_sort(int* a, int n)
{
    if (n < 2) {
        return 0;
    }

    int k = (int)sqrt((double)n);
    if (k < 1) {
        k = 1;
    }

    int** parts = malloc((size_t)k * sizeof * parts);
    int* part_len = malloc((size_t)k * sizeof * part_len);
    int* pos = malloc((size_t)k * sizeof * pos);
    if (parts == NULL || part_len == NULL || pos == NULL) {
        free(parts);
        free(part_len);
        free(pos);
        return -1;
    }

    long long comparisons = 0;
    int offset = 0;
    int allocated = 0;
    for (int j = 0; j < k; ++j) {
        /* Первые n % k частей получают по одному лишнему элементу. */
        part_len[j] = n / k + (j < n % k);
        parts[j] = malloc((size_t)part_len[j] * sizeof * parts[j]);
        if (parts[j] == NULL) {
            break;
        }
        ++allocated;
        pos[j] = 0;
        for (int i = 0; i < part_len[j]; ++i) {
            parts[j][i] = a[offset++];
        }
        comparisons += selection_sort(parts[j], part_len[j]);
    }

    if (allocated == k) {
        for (int i = 0; i < n; ++i) {
            int min_j = -1;
            for (int j = 0; j < k; ++j) {
                if (pos[j] == part_len[j]) {
                    continue;
                }
                if (min_j == -1) {
                    min_j = j;
                }
                else {
                    ++comparisons;
                    if (parts[j][pos[j]] < parts[min_j][pos[min_j]]) {
                        min_j = j;
                    }
                }
            }
            a[i] = parts[min_j][pos[min_j]];
            ++pos[min_j];
        }
    }
    else {
        comparisons = -1;
    }

    for (int j = 0; j < allocated; ++j) {
        free(parts[j]);
    }
    free(parts);
    free(part_len);
    free(pos);
    return comparisons;
}

/* Задача 3. Для каждого шага повторяем проход до исчезновения обменов. */
static long long shell_bubble_sort(int* a, int n)
{
    long long comparisons = 0;

    for (int m = n / 2; m >= 1; m /= 2) {
        int swapped;
        do {
            swapped = 0;
            for (int i = 0; i < n - m; ++i) {
                ++comparisons;
                if (a[i] > a[i + m]) {
                    swap(&a[i], &a[i + m]);
                    swapped = 1;
                }
            }
        } while (swapped);
    }
    return comparisons;
}

static long long find_limits(const int* a, int n, int* amin, int* amax)
{
    long long comparisons = 0;
    *amin = a[0];
    *amax = a[0];

    for (int i = 1; i < n; ++i) {
        ++comparisons;
        if (a[i] < *amin) {
            *amin = a[i];
        }
        ++comparisons;
        if (a[i] > *amax) {
            *amax = a[i];
        }
    }
    return comparisons;
}

static int estimated_index(int value, int amin, int amax, int n)
{
    int j = (int)(((long long)value - amin) * n / ((long long)amax - amin));
    if (j >= n) {
        j = n - 1;
    }
    return j;
}

/* Задача 4. Приближаем элементы к их местам и досортировываем пузырьком. */
static long long exchange_sort(int* a, int n, int m)
{
    if (n < 2) {
        return 0;
    }

    int amin, amax;
    long long comparisons = find_limits(a, n, &amin, &amax);
    ++comparisons;
    if (amax == amin) {
        return comparisons;
    }

    for (int pass = 0; pass < m; ++pass) {
        for (int i = 0; i < n; ++i) {
            int j = estimated_index(a[i], amin, amax, n);
            if (i != j) {
                ++comparisons;
                if ((i < j && a[i] > a[j]) || (i > j && a[i] < a[j])) {
                    swap(&a[i], &a[j]);
                }
            }
        }
    }

    for (int end = n - 1; end > 0; --end) {
        int swapped = 0;
        for (int i = 0; i < end; ++i) {
            ++comparisons;
            if (a[i] > a[i + 1]) {
                swap(&a[i], &a[i + 1]);
                swapped = 1;
            }
        }
        if (!swapped) {
            break;
        }
    }
    return comparisons;
}

/* Задача 7. Значения входного массива должны быть неотрицательными. */
static long long placement_sort(int* a, int n)
{
    if (n < 2) {
        return 0;
    }

    int amin, amax;
    long long comparisons = find_limits(a, n, &amin, &amax);
    ++comparisons;
    if (amax == amin) {
        return comparisons;
    }

    int* out = malloc((size_t)n * sizeof * out);
    if (out == NULL) {
        return -1;
    }
    for (int i = 0; i < n; ++i) {
        out[i] = -1;
    }

    /* Каждый удачный перенос освобождает исходную ячейку массива. */
    for (int i = 0; i < n; ++i) {
        int j = estimated_index(a[i], amin, amax, n);
        if (out[j] == -1) {
            out[j] = a[i];
            a[i] = -1;
        }
    }

    /* Номер ячейки монотонно растёт со значением, поэтому порядок сохранён. */
    int count = 0;
    for (int j = 0; j < n; ++j) {
        if (out[j] != -1) {
            out[count++] = out[j];
        }
    }

    /* Значения, для которых ячейка была занята, вставляем погружением. */
    for (int i = 0; i < n; ++i) {
        if (a[i] != -1) {
            int k = count;
            out[count++] = a[i];
            while (k > 0) {
                ++comparisons;
                if (out[k] >= out[k - 1]) {
                    break;
                }
                swap(&out[k], &out[k - 1]);
                --k;
            }
        }
    }

    for (int i = 0; i < n; ++i) {
        a[i] = out[i];
    }
    free(out);
    return comparisons;
}

/* Задача 10. Считаем каждое выполненное сравнение значений отдельно. */
static int binary_search(const int* arr, int n, int val, long long* comparisons)
{
    int a = 0;
    int b = n - 1;
    *comparisons = 0;

    while (a <= b) {
        int m = a + (b - a) / 2;
        ++*comparisons;
        if (arr[m] == val) {
            return m;
        }
        ++ * comparisons;
        if (arr[m] < val) {
            a = m + 1;
        }
        else {
            b = m - 1;
        }
    }
    return -1;
}

static int interpolation_search(const int* arr, int n, int val,
    long long* comparisons)
{
    int a = 0;
    int b = n - 1;
    *comparisons = 0;

    while (a <= b) {
        /* Проверяем границы по очереди, чтобы точно посчитать сравнения. */
        ++*comparisons;
        if (val < arr[a]) {
            break;
        }
        ++ * comparisons;
        if (val > arr[b]) {
            break;
        }
        ++ * comparisons;
        if (arr[a] == arr[b]) {
            ++*comparisons;
            return arr[a] == val ? a : -1;
        }

        int m = a + (int)(((long long)val - arr[a]) * (b - a)
            / ((long long)arr[b] - arr[a]));
        ++*comparisons;
        if (arr[m] == val) {
            return m;
        }
        ++ * comparisons;
        if (arr[m] < val) {
            a = m + 1;
        }
        else {
            b = m - 1;
        }
    }
    return -1;
}

static const int sizes[] = { 1000, 5000, 10000 };

static void run_sort_task(int task)
{
    const int m = 3;

    switch (task) {
    case 2:
        printf("\nЗадача 2. Однократное слияние с массивом индексов\n");
        break;
    case 3:
        printf("\nЗадача 3. Сортировка Шелла пузырьком с шагом M\n");
        printf("Ориентир O(N^(3/2)), в худшем случае до O(N^2).\n");
        break;
    case 4:
        printf("\nЗадача 4. Обменная сортировка с M = %d предварительными проходами\n", m);
        printf("Ориентир для худшего случая.\n");
        break;
    case 7:
        printf("\nЗадача 7. Сортировка с предварительным размещением\n");
        printf("Ориентиры для лучшего и худшего случаев.\n");
        break;
    }

    printf("    N | Сравнения | Статус | Теоретический ориентир\n");
    for (size_t s = 0; s < sizeof sizes / sizeof sizes[0]; ++s) {
        int n = sizes[s];
        int* a = malloc((size_t)n * sizeof * a);
        if (a == NULL) {
            printf("%5d | %9s | ERROR  | Не удалось выделить память\n", n, "-");
            continue;
        }
        for (int i = 0; i < n; ++i) {
            a[i] = rand() % 100001;
        }

        long long comparisons;
        if (task == 2) {
            comparisons = single_merge_sort(a, n);
        }
        else if (task == 3) {
            comparisons = shell_bubble_sort(a, n);
        }
        else if (task == 4) {
            comparisons = exchange_sort(a, n, m);
        }
        else {
            comparisons = placement_sort(a, n);
        }

        if (comparisons < 0) {
            printf("%5d | %9s | ERROR  | Не удалось выделить память\n", n, "-");
        }
        else {
            printf("%5d | %9lld | %-6s | ", n, comparisons,
                is_sorted(a, n) ? "OK" : "ERROR");
            if (task == 2) {
                printf("N^(3/2) = %.0f\n", n * sqrt((double)n));
            }
            else if (task == 3) {
                printf("N^(3/2) = %.0f, N^2 = %lld (худший случай)\n",
                    n * sqrt((double)n), (long long)n * n);
            }
            else if (task == 4) {
                printf("N^2 = %lld\n", (long long)n * n);
            }
            else {
                printf("N = %d, N^2 = %lld\n", n, (long long)n * n);
            }
        }
        free(a);
    }
}

static void run_search_task(void)
{
    const int queries = 20;

    printf("\nЗадача 10. Двоичный и интерполяционный поиск\n");
    printf("На массив приходится %d успешных запросов.\n", queries);
    printf("В скобках указаны теоретические ориентиры.\n");
    printf("Учитываются сравнения значений, включая проверки границ.\n");

    for (int outlier = 0; outlier <= 1; ++outlier) {
        if (outlier == 0) {
            printf("\nРавномерно возрастающие данные\n");
        }
        else {
            printf("\nПоследний элемент равен 1000000000\n");
        }
        printf("    N | Двоичный (сред. / макс.) | Интерполяционный (сред. / макс.)\n");

        for (size_t s = 0; s < sizeof sizes / sizeof sizes[0]; ++s) {
            int n = sizes[s];
            int* arr = malloc((size_t)n * sizeof * arr);
            if (arr == NULL) {
                printf("%5d | ERROR: не удалось выделить память\n", n);
                continue;
            }

            for (int i = 0; i < n; ++i) {
                arr[i] = outlier ? i + 1 : i * 3 + 5;
            }
            if (outlier) {
                arr[n - 1] = 1000000000;
            }

            long long binary_total = 0, binary_max = 0;
            long long interpolation_total = 0, interpolation_max = 0;
            int ok = 1;
            for (int q = 0; q < queries; ++q) {
                /* Выбираем позиции до n - 2 и отдельно берём n - 1. */
                int index = n - 1;
                if (q < queries - 1) {
                    index = q * (n - 2) / (queries - 2);
                }
                int val = arr[index];
                long long binary_count, interpolation_count;
                int binary_index = binary_search(arr, n, val, &binary_count);
                int interpolation_index =
                    interpolation_search(arr, n, val, &interpolation_count);
                if (binary_index != index || interpolation_index != index) {
                    ok = 0;
                    break;
                }

                binary_total += binary_count;
                interpolation_total += interpolation_count;
                if (binary_count > binary_max) {
                    binary_max = binary_count;
                }
                if (interpolation_count > interpolation_max) {
                    interpolation_max = interpolation_count;
                }
            }

            if (ok) {
                double binary_estimate = log2((double)n);
                printf("%5d | %6.2f / %-3lld (log2 N = %.2f) | %8.2f / %-5lld",
                    n, (double)binary_total / queries, binary_max, binary_estimate,
                    (double)interpolation_total / queries, interpolation_max);
                if (outlier) {
                    printf(" (N = %d, худший случай)\n", n);
                }
                else {
                    printf(" (log2 log2 N = %.2f)\n", log2(binary_estimate));
                }
            }
            else {
                printf("%5d | ERROR: неверный результат поиска\n", n);
            }
            free(arr);
        }
    }
}

int main(void)
{
#ifdef _WIN32
    /* Для вывода в консоль Windows выбираем кодировку строк программы. */
    DWORD console_mode;
    if (GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &console_mode)) {
        original_output_cp = GetConsoleOutputCP();
        if (original_output_cp != 0 && original_output_cp != CP_UTF8
            && atexit(restore_console_output_cp) == 0) {
            SetConsoleOutputCP(CP_UTF8);
        }
    }
#endif

    srand((unsigned int)time(NULL));

    for (;;) {
        printf("\n1 — Задача 2. Однократное слияние\n"
            "2 — Задача 3. Сортировка Шелла пузырьком\n"
            "3 — Задача 4. Обменная сортировка\n"
            "4 — Задача 7. Сортировка с предварительным размещением\n"
            "5 — Задача 10. Двоичный и интерполяционный поиск\n"
            "6 — Запустить все задачи подряд\n"
            "0 — Выход\n"
            "Выберите пункт: ");
        fflush(stdout);

        char choice;
        if (scanf(" %c", &choice) != 1) {
            return 0;
        }

        /* Принимаем один символ меню и пробелы до конца строки. */
        int extra = 0;
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
            if (ch != ' ' && ch != '\t' && ch != '\r') {
                extra = 1;
            }
        }
        if (extra) {
            printf("Введите один номер от 0 до 6.\n");
            continue;
        }

        switch (choice) {
        case '1':
            run_sort_task(2);
            break;
        case '2':
            run_sort_task(3);
            break;
        case '3':
            run_sort_task(4);
            break;
        case '4':
            run_sort_task(7);
            break;
        case '5':
            run_search_task();
            break;
        case '6':
            run_sort_task(2);
            run_sort_task(3);
            run_sort_task(4);
            run_sort_task(7);
            run_search_task();
            break;
        case '0':
            return 0;
        default:
            printf("Введите один номер от 0 до 6.\n");
            break;
        }
    }
}
