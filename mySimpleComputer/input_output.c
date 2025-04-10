#include "../include/myTerm.h"
#include "../include/mySimpleComputer.h"
#include <stdio.h>
#include <stdint.h>

#define RED_TEXT "\x1b[31m"
#define GREEN_TEXT "\x1b[32m"
#define WHITE_BG "\x1b[47m"
#define WHITE_TEXT "\x1b[37m"
#define BLACK_BG "\x1b[40m"
#define RESET_COLORS "\x1b[0m"

int memory[MEMORY_SIZE];
// Функция для отображения памяти
void printMemoryHex() {
    printf("\x1b[2;1H");  // Перемещаем курсор на 2 строку, 1 столбец

    // Первая ячейка: красный текст на белом фоне
    printf(RED_TEXT WHITE_BG);
    int val = memory[0];
    char sign = (val & 0x4000) ? '-' : '+';
    printf("%c%04X  " RESET_COLORS, sign, val & 0x7FFF);  // Показываем все 15 бит (биты 0–14)

    // Остальные ячейки: белый текст на черном фоне
    printf(WHITE_TEXT BLACK_BG);
    for (int i = 1; i < MEMORY_SIZE; i++) {
        if (i % 10 == 0) {
            printf("\n\x1b[%d;1H", 2 + i / 10);
        }

        val = memory[i];
        sign = (val & 0x4000) ? '-' : '+';
        printf("%c%04X  ", sign, val & 0x7FFF);  // Показываем все 15 бит
    }

    printf(RESET_COLORS "\n");
}


// Функция для отображения редактируемой ячейки
void printEditableCell() {
    printf("\x1b[17;1H");  // Перемещаем курсор на 17 строку, 1 столбец

    printf(RED_TEXT WHITE_BG "Редактируемая ячейка (формат)\n");

    // Получаем значение ячейки как 15-битное число (14 бит данных + 1 бит знака)
    uint16_t raw_value = memory[0] & 0x7FFF;  // Без учета бита знака
    int is_negative = memory[0] & 0x4000;     // Проверяем 14-й бит (знак)

    // Десятичное значение (учитываем знак)
    int decimal_value;
    if (is_negative) {
        // Для отрицательных чисел: инвертируем 14 бит и добавляем 1
        decimal_value = -((~raw_value & 0x3FFF) + 1);
    } else {
        decimal_value = raw_value;
    }
    
    printf(WHITE_TEXT BLACK_BG "dec: %6d  | ", decimal_value);

    // Восьмеричное значение (полное 15-битное представление)
    printf("oct: %6o  | ", memory[0] & 0x7FFF);

    // Шестнадцатеричное значение (полное 15-битное представление)
    printf("hex: %04X   | ", memory[0] & 0x7FFF);

    // Двоичное значение (15 бит)
    printf("bin: ");
    for (int i = 14; i >= 0; i--) {
        printf("%d", (memory[0] >> i) & 1);
    }
    printf(RESET_COLORS "\n");
}




// Функция для отображения аккумулятора
void printAccumulator() {
    mt_gotoXY(2, 80);  // Позиция для вывода аккумулятора
    printf(RED_TEXT BLACK_BG "Аккумулятор\n");
    mt_setfgcolor(WHITE);
    mt_setbgcolor(BLACK);

    int acc;
    sc_accumulatorGet(&acc);

    mt_gotoXY(3, 75);
    printf("sc: %04X    hex: %04X \n", acc, acc & 0x7FFF);
    mt_setdefaultcolor();
}

// Функция для отображения регистра флагов
void printFlags() {
    mt_gotoXY(2, 110);  // Позиция для вывода флагов
    printf(RED_TEXT BLACK_BG "Регистр флагов\n");
    mt_setfgcolor(WHITE);
    mt_setbgcolor(BLACK);

    int p, zero, m = 0, t, e;
    sc_regGet(FLAG_OVERFLOW, &p);
    sc_regGet(FLAG_DIVISION_BY_ZERO, &zero);
    sc_regGet(FLAG_MEMORY_ERROR, &m);
    sc_regGet(FLAG_INVALID_COMMAND     , &t);
    sc_regGet(FLAG_IGNORE_CLOCK        , &e);

    mt_gotoXY(3, 110);
    printf("%c   %c   %c   %c   %c ",
    p ? 'P' : '_', zero ? '0' : '_', m ? 'M' : '_', t ? 'T' : '_', e ? 'E' : '_');
    printf("\n");
    mt_setdefaultcolor();
}

// Функция для отображения счетчика команд
void printCounters() {
    mt_gotoXY(5, 75);
    printf(RED_TEXT BLACK_BG "Счетчик команд\n");
    mt_setfgcolor(WHITE);
    mt_setbgcolor(BLACK);

    int ic;
    sc_icounterGet(&ic);

    mt_gotoXY(6, 75);
    printf("T:00      IC:%04X \n", ic & 0x7FFF);
    mt_setdefaultcolor();

    mt_gotoXY(30, 1);
}

// Функция для отображения панели "Команда"
void printCommandPanel() {
    mt_gotoXY(5, 115);  // Заголовок панели "Команда"
    printf(RED_TEXT BLACK_BG "Команда\n");
    mt_setfgcolor(WHITE);
    mt_setbgcolor(BLACK);

    int value;
    // Читаем значение из первой ячейки памяти (ячейка 0)
    sc_memoryGet(0, &value);

    int sign, command, operand;
    // Декодируем команду из значения в ячейке памяти
    if (sc_commandDecode(value, &sign, &command, &operand) == 0) {
        // Выводим в нужном формате
        mt_gotoXY(6, 115);
        printf("%c %02X : %02X\n", sign ? '-' : '+', command, operand);
    } else {
        mt_gotoXY(6, 115);
        printf("Неверная команда\n");
    }

    mt_setdefaultcolor();
    mt_gotoXY(30, 1);
}




void in_out(int addresses[5]) {
    printf("\x1b[20;1H");  // Перемещаем курсор на 20 строку, 1 столбец
    
    // Заголовок: зеленый текст на белом фоне
    printf(GREEN_TEXT WHITE_BG "IN--OUT" RESET_COLORS "\n");
    
    for (int i = 0; i < 5; i++) {
        int address = addresses[i];
        if (address < 0 || address >= MEMORY_SIZE) {
            printf("Адрес %02X недопустим\n", address);
            continue;
        }

        // Получаем значение ячейки памяти
        int16_t value = (int16_t)(memory[address] & 0xFFFF);

        // Определяем знак значения
         char sign = (value & 0x8000) ? '-' : '+';

        // Включаем белый фон только для выводимого текста
        printf(BLACK_BG "%02X> %c%04X" RESET_COLORS "\n", 
               address,sign,  value & 0x7FFF);
    }
}
void printDecodedCommand(int value) {
    int sign, command, operand;
    sc_commandDecode(value, &sign, &command, &operand);
    
    printf("Decoded command:\n");
    printf("Sign: %s\n", sign ? "-" : "+");
    printf("Command: %d (0x%X)\n", command, command);
    printf("Operand: %d (0x%%X)\n", operand, operand);
}
