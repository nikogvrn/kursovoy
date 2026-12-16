#define _CRT_SECURE_NO_WARNINGS

#include <math.h>
#include <stdio.h>
#include <string.h>
#include "process.h"

// Запрашивает параметры контроля и возвращает их структурой.
ControlParams read_control_params(void)
{
    ControlParams params = { 48.0, 10.0 };

    printf("Введите базовое значение Q0: ");
    scanf("%lf", &params.baz_q);

    printf("Введите допустимое отклонение в процентах: ");
    scanf("%lf", &params.otklon_pct);

    return params;
}

// Читает одно число из входного потока.
ReadStatus read_measurement(FILE* fail_vh, double* x)
{
    int result;
    int character;

    result = fscanf(fail_vh, "%lf", x);

    if (result == 1) {
        return READ_OK;
    }

    if (result == EOF) {
        if (ferror(fail_vh)) {
            return READ_IO_ERROR;
        }

        return READ_EOF;
    }

    while ((character = fgetc(fail_vh)) != '\n' &&
        character != EOF) {
    }

    if (ferror(fail_vh)) {
        return READ_IO_ERROR;
    }

    return READ_ERROR;
}

// Вычисляет Q(X) по формуле задания.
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

// Определяет состояние Q относительно контрольных границ.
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

// Проверяет X, рассчитывает Q и определяет состояние.
MeasurementResult process_measurement(
    double x,
    double niz_gr,
    double verh_gr
)
{
    MeasurementResult result;

    result.measurement_status = MEASUREMENT_OUT_OF_RANGE;
    result.q = 0.0;
    result.sost_status = STATE_NORMAL;

    if (x < 5.0 || x > 80.0) {
        return result;
    }

    if (x <= 28.0) {
        result.measurement_status = MEASUREMENT_FORMULA_UNDEFINED;
        return result;
    }

    result.q = calculate_q(x);
    result.sost_status = determine_state(
        result.q,
        niz_gr,
        verh_gr
    );
    result.measurement_status = MEASUREMENT_OK;

    return result;
}

// Обрабатывает input.txt или stdin и записывает результаты в файл.
int process_file(
    InputMode input_mode,
    const char* input_file_name,
    const char* output_file_name,
    ControlParams params
)
{
    FILE* fail_vh;
    FILE* fail_vyh;

    int close_input_file = 0;
    int error_input = 0;
    int poln = 0;

    ReadStatus status;
    MeasurementResult result;

    double niz_gr;
    double verh_gr;
    double x;

    char sost[100];

    niz_gr = params.baz_q *
        (1.0 - params.otklon_pct / 100.0);
    verh_gr = params.baz_q *
        (1.0 + params.otklon_pct / 100.0);

    if (input_mode == INPUT_FROM_STDIN) {
        fail_vh = stdin;
        printf("Введите измерения по одному на строку.\n");
        printf("Для завершения нажмите Ctrl+Z, затем Enter.\n");
    }
    else {
        fail_vh = fopen(input_file_name, "r");

        if (fail_vh == NULL) {
            fprintf(stderr, "Ошибка: не удалось открыть файл %s.\n",
                input_file_name);
            return 1;
        }

        close_input_file = 1;
    }

    fail_vyh = fopen(output_file_name, "w");

    if (fail_vyh == NULL) {
        fprintf(stderr, "Ошибка: не удалось создать файл %s.\n",
            output_file_name);

        if (close_input_file) {
            fclose(fail_vh);
        }

        return 1;
    }

    printf("\nСостояние программы: РАБОТА.\n");
    printf("Границы Q: от %.2f до %.2f.\n\n", niz_gr, verh_gr);

    fprintf(fail_vyh,
        "Параметры контроля: Q0 = %.2f, отклонение = %.2f%%, "
        "границы Q = [%.2f; %.2f].\n\n",
        params.baz_q,
        params.otklon_pct,
        niz_gr,
        verh_gr);

    while (1) {
        status = read_measurement(fail_vh, &x);

        if (status == READ_EOF) {
            break;
        }

        if (status == READ_IO_ERROR) {
            fprintf(stderr, "Ошибка чтения входного потока.\n");
            fprintf(fail_vyh, "Ошибка чтения входного потока.\n");
            error_input = 1;
            break;
        }

        poln = 1;

        if (status == READ_ERROR) {
            fprintf(stderr,
                "Ошибка: некорректная запись пропущена.\n");
            fprintf(fail_vyh,
                "Ошибка: некорректная запись пропущена.\n");
            error_input = 1;
            continue;
        }

        result = process_measurement(x, niz_gr, verh_gr);

        if (result.measurement_status == MEASUREMENT_OUT_OF_RANGE) {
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

        if (result.measurement_status ==
            MEASUREMENT_FORMULA_UNDEFINED) {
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

        if (result.sost_status == STATE_NORMAL) {
            strcpy(sost, "НОРМА");
        }
        else if (result.sost_status == STATE_WARNING_LOW) {
            snprintf(sost, sizeof(sost),
                "ПРЕДУПРЕЖДЕНИЕ (Q ниже %.2f)", niz_gr);
        }
        else {
            snprintf(sost, sizeof(sost),
                "ПРЕДУПРЕЖДЕНИЕ (Q выше %.2f)", verh_gr);
        }

        printf("Показание: X = %.2f, Q = %.2f, состояние: %s.\n",
            x, result.q, sost);
        fprintf(fail_vyh,
            "Показание: X = %.2f, Q = %.2f, состояние: %s.\n",
            x, result.q, sost);
    }

    if (status == READ_EOF && !poln) {
        fprintf(stderr, "Ошибка: входной источник пуст.\n");
        fprintf(fail_vyh, "Ошибка: входной источник пуст.\n");
        error_input = 1;
    }

    printf("Состояние программы: КОНЕЦ. Результаты записаны в %s.\n",
        output_file_name);
    fprintf(fail_vyh, "Состояние программы: КОНЕЦ.\n");

    if (close_input_file) {
        fclose(fail_vh);
    }
    else {
        clearerr(stdin);
    }

    fclose(fail_vyh);

    return error_input;
}