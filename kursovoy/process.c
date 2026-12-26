#define _CRT_SECURE_NO_WARNINGS
#include <math.h>
#include <stdio.h>
#include "process.h"

/* Считывает параметры контроля, введённые пользователем. */
ControlParams read_control_params(void)
{
    ControlParams params = { 48.0, 10.0 };

    printf("Введите базовое значение Q0: ");
    scanf("%lf", &params.baz_q);

    printf("Введите допустимое отклонение в процентах: ");
    scanf("%lf", &params.otklon_pct);

    return params;
}

/* Читает одно значение X из входного потока. */
ReadStatus read_measurement(FILE* input, double* x)
{
    int result;
    int character;

    result = fscanf(input, "%lf", x);

    if (result == 1) {
        if (*x == 0.0)
            return READ_STOP;
        return READ_OK;
    }

    if (result == EOF)
        return ferror(input) ? READ_IO_ERROR : READ_EOF;

    while ((character = fgetc(input)) != '\n' && character != EOF) {
    }

    return ferror(input) ? READ_IO_ERROR : READ_ERROR;
}

/* Вычисляет значение Q по формуле варианта 9. */
double calculate_q(double x)
{
    if (x < 30.0)
        return 3.0 * log(x - 28.0) + 10.0;

    if (x <= 55.0)
        return 2.0 * (x - 42.5) + 48.0;

    return 5.0 * sqrt(x - 54.0) + 58.0;
}

/* Определяет состояние Q относительно границ контроля. */
ProcessState determine_state(double q, double niz_gr, double verh_gr)
{
    if (q < niz_gr)
        return STATE_WARNING_LOW;

    if (q > verh_gr)
        return STATE_WARNING_HIGH;

    return STATE_NORMAL;
}

/* Проверяет X, вычисляет Q и формирует результат измерения. */
MeasurementResult process_measurement(double x, double niz_gr, double verh_gr)
{
    MeasurementResult result;

    result.measurement_status = MEASUREMENT_OUT_OF_RANGE;
    result.q = 0.0;
    result.sost_status = STATE_NORMAL;

    if (x < 5.0 || x > 80.0)
        return result;

    if (x <= 28.0) {
        result.measurement_status = MEASUREMENT_FORMULA_UNDEFINED;
        return result;
    }

    result.q = calculate_q(x);
    result.sost_status = determine_state(result.q, niz_gr, verh_gr);
    result.measurement_status = MEASUREMENT_OK;

    return result;
}

/* Вычисляет нижнюю и верхнюю границы контроля. */
void calculate_limits(ControlParams params, double* niz_gr, double* verh_gr)
{
    *niz_gr = params.baz_q *
        (1.0 - params.otklon_pct / 100.0);

    *verh_gr = params.baz_q *
        (1.0 + params.otklon_pct / 100.0);
}

/* Формирует текст состояния для вывода пользователю. */
void format_state(ProcessState state, double niz_gr, double verh_gr,
    char* buf, size_t n)
{
    if (state == STATE_NORMAL)
        snprintf(buf, n, "НОРМА");
    else if (state == STATE_WARNING_LOW)
        snprintf(buf, n, "ПРЕДУПРЕЖДЕНИЕ: Q ниже %.2f", niz_gr);
    else if (state == STATE_WARNING_HIGH)
        snprintf(buf, n, "ПРЕДУПРЕЖДЕНИЕ: Q выше %.2f", verh_gr);
    else
        snprintf(buf, n,
            "АВАРИЯ: два последовательных выхода за границы");
}

/* Выводит сообщение об ошибке на экран и в выходной файл. */
void report_error(FILE* output, const char* message)
{
    fprintf(stderr, "%s\n", message);

    if (output != NULL)
        fprintf(output, "%s\n", message);
}

/* Открывает входной файл или выбирает stdin. */
static FILE* open_input(InputMode input_mode, const char* input_file_name,
    int* need_close)
{
    if (input_mode == INPUT_FROM_STDIN) {
        *need_close = 0;
        return stdin;
    }

    *need_close = 1;
    return fopen(input_file_name, "r");
}

/* Обрабатывает одно измерение и правило двух выходов подряд. */
int process_one_measurement(FILE* output, double x, double niz_gr,
    double verh_gr, int* measurements_count, int* consecutive_out)
{
    MeasurementResult result;
    ProcessState output_state;
    char state_text[120];
    char message[200];

    result = process_measurement(x, niz_gr, verh_gr);

    if (result.measurement_status == MEASUREMENT_OUT_OF_RANGE) {
        snprintf(message, sizeof(message),
            "Ошибка: X = %.2f вне диапазона 5–80. Показание пропущено.",
            x);
        report_error(output, message);
        return 1;
    }

    if (result.measurement_status == MEASUREMENT_FORMULA_UNDEFINED) {
        snprintf(message, sizeof(message),
            "Ошибка: формула не определена для X = %.2f. Показание пропущено.",
            x);
        report_error(output, message);
        return 1;
    }

    (*measurements_count)++;

    if (result.sost_status == STATE_NORMAL) {
        *consecutive_out = 0;
        output_state = STATE_NORMAL;
    }
    else {
        (*consecutive_out)++;

        if (*consecutive_out >= 2)
            output_state = STATE_ALARM;
        else
            output_state = result.sost_status;
    }

    format_state(output_state, niz_gr, verh_gr,
        state_text, sizeof(state_text));

    printf("Показание %d: X = %.2f, Q = %.2f, состояние: %s.\n",
        *measurements_count, x, result.q, state_text);

    fprintf(output,
        "Показание %d: X = %.2f, Q = %.2f, состояние: %s.\n",
        *measurements_count, x, result.q, state_text);

    return 0;
}

/* Выводит сведения о начале обработки. */
static void print_start_info(FILE* output, ControlParams params,
    double niz_gr, double verh_gr)
{
    printf("\nСостояние программы: РАБОТА.\n");
    printf("Границы Q: от %.2f до %.2f.\n\n", niz_gr, verh_gr);

    fprintf(output,
        "Параметры контроля: Q0 = %.2f, отклонение = %.2f%%, "
        "границы Q = [%.2f; %.2f].\n\n",
        params.baz_q, params.otklon_pct, niz_gr, verh_gr);
}

/* Выводит итог и закрывает потоки. */
static void finish_processing(FILE* input, FILE* output, int need_close,
    int measurements_count, const char* output_file_name)
{
    printf("Состояние программы: КОНЕЦ. Результаты записаны в %s.\n",
        output_file_name);

    fprintf(output,
        "Состояние программы: КОНЕЦ. Обработано измерений: %d.\n",
        measurements_count);

    if (need_close)
        fclose(input);
    else
        clearerr(stdin);

    fclose(output);
}

/* Организует потоковую обработку входного потока. */
int process_file(InputMode input_mode, const char* input_file_name,
    const char* output_file_name, ControlParams params)
{
    FILE* input;
    FILE* output;
    int need_close;
    int error_input = 0;
    int measurements_count = 0;
    int consecutive_out = 0;
    int had_valid_measurement = 0;
    double x;
    double niz_gr;
    double verh_gr;
    ReadStatus status;
    char message[200];

    calculate_limits(params, &niz_gr, &verh_gr);

    input = open_input(input_mode, input_file_name, &need_close);
    if (input == NULL) {
        snprintf(message, sizeof(message),
            "Ошибка: не удалось открыть файл %s.", input_file_name);
        report_error(NULL, message);
        return 1;
    }

    output = fopen(output_file_name, "w");
    if (output == NULL) {
        report_error(NULL, "Ошибка: не удалось создать выходной файл.");

        if (need_close)
            fclose(input);

        return 1;
    }

    print_start_info(output, params, niz_gr, verh_gr);

    while (1) {
        status = read_measurement(input, &x);

        if (status == READ_EOF || status == READ_STOP)
            break;

        if (status == READ_IO_ERROR) {
            report_error(output, "Ошибка чтения входного потока.");
            error_input = 1;
            break;
        }

        if (status == READ_ERROR) {
            report_error(output, "Ошибка: некорректная запись пропущена.");
            error_input = 1;
            continue;
        }

        if (process_one_measurement(output, x, niz_gr, verh_gr,
            &measurements_count, &consecutive_out) != 0) {
            error_input = 1;
            continue;
        }

        had_valid_measurement = 1;
    }

    if (!had_valid_measurement) {
        report_error(output,
            "Ошибка: входной файл пуст или не содержит измерений.");
        error_input = 1;
    }

    finish_processing(input, output, need_close,
        measurements_count, output_file_name);

    return error_input;
}