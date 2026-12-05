#define _CRT_SECURE_NO_WARNINGS

#include <iso646.h>
#include <locale.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

int read_measurement(FILE* fail_vh, double* x);
double calculate_q(double x);
int determine_state(double q, double niz_gr, double verh_gr);

int main(void)
{
    int error_input = 0;
    int status;
    int poln = 0;

    double baz_q;
    double otklon_pct;
    double niz_gr;
    double verh_gr;
    double x;
    double q;

    char sost[50];

    FILE* fail_vh;
    FILE* fail_vyh;

    setlocale(LC_CTYPE, "RUS");

    printf("Программа мониторинга реактора: контроль расхода охлаждающей жидкости.\n");
    printf("Состояние программы: ИНИЦИАЛИЗАЦИЯ.\n");
    printf("Настройте параметры контроля.\n");

    printf("Введите базовое значение Q0: ");
    scanf("%lf", &baz_q);

    printf("Введите допустимое отклонение в процентах: ");
    scanf("%lf", &otklon_pct);
    

    niz_gr = baz_q * (1.0 - otklon_pct / 100.0);
    verh_gr = baz_q * (1.0 + otklon_pct / 100.0);

    fail_vh = fopen("input.txt", "r");
    if (fail_vh == NULL) {
        printf("Ошибка: не удалось открыть файл input.txt.\n");
        return 1;
    }

    fail_vyh = fopen("results.txt", "w");
    if (fail_vyh == NULL) {
        printf("Ошибка: не удалось создать файл results.txt.\n");
        fclose(fail_vh);
        return 1;
    }

    printf("\nСостояние программы: РАБОТА.\n");
    printf("Границы Q: от %.2f до %.2f.\n\n", niz_gr, verh_gr);

    fprintf(fail_vyh, "Параметры контроля: Q0 = %.2f, отклонение = %.2f%%, границы Q = [%.2f; %.2f].\n\n", baz_q, otklon_pct, niz_gr, verh_gr);

    while (1) {
        status = read_measurement(fail_vh, &x);

        if (status == 0) {
            break;
        }

        if (status == -1) {
            printf("Ошибка: в файле встретилась некорректная запись.\n");
            fprintf(fail_vyh,
                "Ошибка: в файле встретилась некорректная запись.\n");
            error_input = 1;
            break;
        }

        poln = 1;

        if (x < 5.0 or x > 80.0) {
            printf("Измерение пропущено: X должно быть в диапазоне 5–80.\n");
            fprintf(fail_vyh,
                "Измерение пропущено: X должно быть в диапазоне 5–80.\n");
            error_input = 1;
            continue;
        }

        if (x <= 28.0) {
            printf("Измерение X = %.2f пропущено: формула не определена при X ≤ 28.\n", x);
            fprintf(fail_vyh,
                "Измерение X = %.2f пропущено: формула не определена при X ≤ 28.\n", x);
            error_input = 1;
            continue;
        }

        q = calculate_q(x);

        if (determine_state(q, niz_gr, verh_gr) == 1) {
            strcpy(sost, "НОРМА");
        }
        else {
            strcpy(sost, "ПРЕДУПРЕЖДЕНИЕ");
        }

        printf("Показание: X = %.2f, Q = %.2f, состояние: %s.\n", x, q, sost);
        fprintf(fail_vyh,
            "Показание: X = %.2f, Q = %.2f, состояние: %s.\n", x, q, sost);
    }

    if (status == 0 and not poln) {
        printf("Ошибка: файл input.txt пуст.\n");
        fprintf(fail_vyh, "Ошибка: файл input.txt пуст.\n");
        error_input = 1;
    }

    printf("Состояние программы: КОНЕЦ. Результаты записаны в results.txt.\n");
    fprintf(fail_vyh, "Состояние программы: КОНЕЦ.\n");

    fclose(fail_vh);
    fclose(fail_vyh);

    if (error_input) {
        return 1;
    }
    else {
        return 0;
    }
}

int read_measurement(FILE* fail_vh, double* x)
{
    int result;

    result = fscanf(fail_vh, "%lf", x);

    if (result == 1) {
        return 1;
    }
    else if (result == 0) {
        return -1;
    }
    else {
        return 0;
    }
}

double calculate_q(double x)
{
    if (x < 30.0) {
        return 3.0 * log(x - 28.0) + 10.0;
    }
    else if (x <= 55.0) {
        return 2.0 * (x - 42.5) + 48.0;
    }
    else {
        return 5.0 * sqrt(x - 54.0) + 58.0;
    }
}

int determine_state(double q, double niz_gr, double verh_gr)
{
    if (q >= niz_gr and q <= verh_gr) {
        return 1;
    }
    else {
        return 0;
    }
}