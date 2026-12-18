#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <locale.h>
#include <math.h>
#include <string.h>

double calculate_q(double x)
{
    if (x < 30.0) {
        return 3.0 * log(x - 30.0 + 2.0) + 10.0;
    }
    else if (x <= 55.0) {
        return 2.0 * (x - 42.5) + 48.0;
    }
    else {
        return 5.0 * sqrt(x - 55.0 + 1.0) + 58.0;
    }
}

int main(void)
{
    double x;
    double q;

    double q0 = 48.0;
    double allowed_deviation_percent = 10.0;
    double q_lower_limit;
    double q_upper_limit;

    int consecutive_violations = 0;
    char state[30];

    setlocale(LC_CTYPE, "RUS");

    q_lower_limit = q0 * (1.0 - allowed_deviation_percent / 100.0);
    q_upper_limit = q0 * (1.0 + allowed_deviation_percent / 100.0);

    printf("Программа расчёта Q и базового контроля расхода "
        "охлаждающей жидкости реактора.\n");
    printf("Базовое значение Q0 = %.2f, допустимое отклонение = %.2f%%.\n",
        q0, allowed_deviation_percent);
    printf("Контрольные границы Q: от %.2f до %.2f.\n",
        q_lower_limit, q_upper_limit);
    printf("Для завершения введите 0.\n\n");

    while (1) {
        printf("Введите расход X от 5 до 80 л/мин: ");

        if (scanf("%lf", &x) != 1) {
            printf("Ошибка: нужно ввести число.\n");
            return 1;
        }

        if (x == 0.0) {
            break;
        }

        if (x < 5.0) {
            printf("Ошибка: X должен быть в диапазоне от 5 до 80.\n\n");
            consecutive_violations = 0;
            continue;
        }

        if (x > 80.0) {
            printf("Ошибка: X должен быть в диапазоне от 5 до 80.\n\n");
            consecutive_violations = 0;
            continue;
        }

        if (x <= 28.0) {
            printf("По заданной формуле расчёт невозможен: требуется X > 28.\n\n");
            consecutive_violations = 0;
            continue;
        }

        q = calculate_q(x);

        if (q < q_lower_limit) {
            consecutive_violations++;
        }
        else if (q > q_upper_limit) {
            consecutive_violations++;
        }
        else {
            consecutive_violations = 0;
        }

        if (consecutive_violations == 0) {
            strcpy(state, "НОРМА");
        }
        else if (consecutive_violations == 1) {
            strcpy(state, "ПРЕДУПРЕЖДЕНИЕ");
        }
        else {
            strcpy(state, "ТРЕВОГА");
        }

        printf("X = %.2f, Q(X) = %.2f, состояние: %s.\n\n",
            x, q, state);
    }

    printf("Состояние программы: КОНЕЦ.\n");

    return 0;
}