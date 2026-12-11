#define _CRT_SECURE_NO_WARNINGS
#include <locale.h>
#include <stdio.h>
#include "process.h"

int main()
{
    setlocale(LC_CTYPE, "RUS");
    int menu_punkt;
    int result;

    double baz_q = 48.0;
    double otklon_pct = 10.0;

    printf("Программа мониторинга реактора: контроль расхода охлаждающей жидкости.\n");

    menu_punkt = -1;

    while (menu_punkt != 0) {
        printf("\nГлавное меню:\n1 — задать параметры контроля\n2 — выполнить обработку input.txt\n0 — выход\nВыберите пункт: ");
        scanf("%d", &menu_punkt);

        switch (menu_punkt) {
        case 1:
            read_control_params(&baz_q, &otklon_pct);
            break;

        case 2:
            result = process_file(baz_q, otklon_pct);

            if (result != 0) {
                fprintf(stderr, "Обработка завершилась с ошибками.\n");
            }

            menu_punkt = 0;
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