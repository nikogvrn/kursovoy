#define _CRT_SECURE_NO_WARNINGS
#include <locale.h>
#include <stdio.h>
#include "process.h"

int main(void)
{
    ControlParams params = { 48.0, 10.0 };

    char input_file_name[100] = "input.txt";
    char output_file_name[100] = "results.txt";

    int menu_punkt = -1;
    int result;

    setlocale(LC_CTYPE, "RUS");

    printf("Программа мониторинга реактора: "
        "контроль расхода охлаждающей жидкости.\n");

    while (menu_punkt != 0) {
        printf("\nГлавное меню:\n");
        printf("1 — задать параметры контроля\n");
        printf("2 — задать имя входного файла\n");
        printf("3 — задать имя выходного файла\n");
        printf("4 — обработать входной файл\n");
        printf("5 — обработать данные из stdin\n");
        printf("0 — выход\n");
        printf("Выберите пункт: ");

        scanf("%d", &menu_punkt);

        switch (menu_punkt) {
        case 1:
            params = read_control_params();
            break;

        case 2:
            printf("Введите имя входного файла: ");
            scanf("%99s", input_file_name);
            break;

        case 3:
            printf("Введите имя выходного файла: ");
            scanf("%99s", output_file_name);
            break;

        case 4:
            result = process_file(
                INPUT_FROM_FILE,
                input_file_name,
                output_file_name,
                params
            );

            if (result != 0) {
                fprintf(stderr, "Обработка завершилась с ошибками.\n");
            }
            break;

        case 5:
            result = process_file(
                INPUT_FROM_STDIN,
                input_file_name,
                output_file_name,
                params
            );

            if (result != 0) {
                fprintf(stderr, "Обработка завершилась с ошибками.\n");
            }
            break;

        case 0:
            printf("Работа программы завершена.\n");
            break;

        default:
            fprintf(stderr, "Ошибка: выберите пункт из меню.\n");
            break;
        }
    }

    return 0;
}