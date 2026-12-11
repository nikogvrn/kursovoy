#define _CRT_SECURE_NO_WARNINGS
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "process.h"

//Запрашивает параметры контроля.
void read_control_params(double* baz_q, double* otklon_pct)
{
    printf("Введите базовое значение Q0: ");
    scanf("%lf", baz_q);

    printf("Введите допустимое отклонение в процентах: ");
    scanf("%lf", otklon_pct);
}

//Читает одно число из входного файла.
ReadStatus read_measurement(FILE* fail_vh, double* x)
{
    int result;

    result = fscanf(fail_vh, "%lf", x);

    if (result == 1) {
        return READ_OK;
    }
    else if (result == 0 || ferror(fail_vh)) {
        return READ_ERROR;
    }
    else {
        return READ_EOF;
    }
}

//Вычисляет Q(X) по формуле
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

//Определяет, находится ли Q в допустимых границах.
ProcessState determine_state(double q, double niz_gr, double verh_gr)
{
    if (q < niz_gr) {
        return STATE_WARNING_LOW;
    }
    else if (q > verh_gr) {
        return STATE_WARNING_HIGH;
    }
    else {
        return STATE_NORMAL;
    }
}

//Проверяет показание X, вычисляет Q и определяет состояние.
MeasurementStatus process_measurement(
    double x,
    double niz_gr,
    double verh_gr,
    double* q,
    ProcessState* sost_status
)
{
    if (x < 5.0 || x > 80.0) {
        return MEASUREMENT_OUT_OF_RANGE;
    }

    if (x <= 28.0) {
        return MEASUREMENT_FORMULA_UNDEFINED;
    }

    *q = calculate_q(x);
    *sost_status = determine_state(*q, niz_gr, verh_gr);

    return MEASUREMENT_OK;
}

//Обрабатывает показания из input.txt и записывает результаты в results.txt.
int process_file(double baz_q, double otklon_pct)
{
    FILE* fail_vh;
    FILE* fail_vyh;

    int error_input = 0;
    int poln = 0;

    ReadStatus status;
    MeasurementStatus measurement_status;
    ProcessState sost_status;

    double niz_gr;
    double verh_gr;
    double x;
    double q;

    char sost[100];

    niz_gr = baz_q * (1.0 - otklon_pct / 100.0);
    verh_gr = baz_q * (1.0 + otklon_pct / 100.0);

    fail_vh = fopen("input.txt", "r");
    if (fail_vh == NULL) {
        fprintf(stderr, "Ошибка: не удалось открыть файл input.txt.\n");
        return 1;
    }

    fail_vyh = fopen("results.txt", "w");
    if (fail_vyh == NULL) {
        fprintf(stderr, "Ошибка: не удалось создать файл results.txt.\n");
        fclose(fail_vh);
        return 1;
    }

    printf("\nСостояние программы: РАБОТА.\n");
    printf("Границы Q: от %.2f до %.2f.\n\n", niz_gr, verh_gr);

    fprintf(fail_vyh,
        "Параметры контроля: Q0 = %.2f, отклонение = %.2f%%, "
        "границы Q = [%.2f; %.2f].\n\n",
        baz_q, otklon_pct, niz_gr, verh_gr);

    while (1) {
        status = read_measurement(fail_vh, &x);

        if (status == READ_EOF) {
            break;
        }

        if (status == READ_ERROR) {
            fprintf(stderr,
                "Ошибка: во входном файле некорректная запись "
                "или ошибка чтения.\n");
            fprintf(fail_vyh,
                "Ошибка: некорректная запись или ошибка чтения.\n");
            error_input = 1;
            break;
        }

        poln = 1;

        measurement_status = process_measurement(
            x, niz_gr, verh_gr, &q, &sost_status
        );

        if (measurement_status == MEASUREMENT_OUT_OF_RANGE) {
            fprintf(stderr,
                "Ошибка: X = %.2f вне диапазона 5–80. "
                "Показание пропущено.\n",
                x);
            fprintf(fail_vyh,
                "Ошибка: X = %.2f вне диапазона 5–80. "
                "Показание пропущено.\n",
                x);
            error_input = 1;
            continue;
        }

        if (measurement_status == MEASUREMENT_FORMULA_UNDEFINED) {
            fprintf(stderr,
                "Ошибка: формула не определена для X = %.2f. "
                "Показание пропущено.\n",
                x);
            fprintf(fail_vyh,
                "Ошибка: формула не определена для X = %.2f. "
                "Показание пропущено.\n",
                x);
            error_input = 1;
            continue;
        }

        if (sost_status == STATE_NORMAL) {
            strcpy(sost, "НОРМА");
        }
        else if (sost_status == STATE_WARNING_LOW) {
            snprintf(sost, sizeof(sost),
                "ПРЕДУПРЕЖДЕНИЕ (Q ниже %.2f)", niz_gr);
        }
        else {
            snprintf(sost, sizeof(sost),
                "ПРЕДУПРЕЖДЕНИЕ (Q выше %.2f)", verh_gr);
        }

        printf("Показание: X = %.2f, Q = %.2f, состояние: %s.\n",
            x, q, sost);
        fprintf(fail_vyh,
            "Показание: X = %.2f, Q = %.2f, состояние: %s.\n",
            x, q, sost);
    }

    if (status == READ_EOF && !poln) {
        fprintf(stderr, "Ошибка: файл input.txt пуст.\n");
        fprintf(fail_vyh, "Ошибка: файл input.txt пуст.\n");
        error_input = 1;
    }

    printf("Состояние программы: КОНЕЦ. Результаты записаны в results.txt.\n");
    fprintf(fail_vyh, "Состояние программы: КОНЕЦ.\n");

    fclose(fail_vh);
    fclose(fail_vyh);

    return error_input;
}