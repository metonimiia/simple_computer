#include "../include/myTerm.h"
#include "../include/mySimpleComputer.h"
#include "../include/bc_chars.h"
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/io.h>
#include <sys/stat.h>
#include <time.h>

#define RED_TEXT "\x1b[31m"
#define GREEN_TEXT "\x1b[32m"
#define WHITE_BG "\x1b[47m"
#define WHITE_TEXT "\x1b[37m"
#define BLACK_BG "\x1b[40m"
#define RESET_COLORS "\x1b[0m"

int memory[MEMORY_SIZE];
// Функция для отображения памяти
void printMemoryHex() {
    bc_box(1, 1, 73, 16, WHITE, BLACK, "Оперативная память", RED, BLACK);
    mt_gotoXY(2, 2);

    printf(RED_TEXT WHITE_BG);
    int val = memory[0];
    char sign = (val & 0x4000) ? '-' : '+';
    printf("%c%04X  " RESET_COLORS, sign, val & 0x7FFF);

    printf(WHITE_TEXT BLACK_BG);
    for (int i = 1; i < MEMORY_SIZE; i++) {
        if (i % 10 == 0) {
            printf("\n\x1b[%d;2H", 2 + i / 10);
        }

        val = memory[i];
        sign = (val & 0x4000) ? '-' : '+';
        printf("%c%04X  ", sign, val & 0x7FFF);
    }

    printf(RESET_COLORS "\n");
}

// Функция для отображения редактируемой ячейки
void printEditableCell() {
    bc_box(1, 16, 73, 19, WHITE, BLACK, "Редактируемая ячейка (формат)", RED, WHITE);
    mt_gotoXY(17, 2);

    uint16_t raw_value = memory[0] & 0x7FFF;
    int is_negative = memory[0] & 0x4000;

    int decimal_value;
    if (is_negative) {
        decimal_value = -((~raw_value & 0x3FFF) + 1);
    } else {
        decimal_value = raw_value;
    }

    printf(WHITE_TEXT BLACK_BG);
    printf("dec: %6d  | ", decimal_value);
    printf("oct: %6o  | ", memory[0] & 0x7FFF);
    printf("hex: %04X   | ", memory[0] & 0x7FFF);
    printf("bin: ");
    for (int i = 14; i >= 0; i--) {
        printf("%d", (memory[0] >> i) & 1);
    }
    printf(RESET_COLORS "\n");
}

// Функция для отображения аккумулятора
void printAccumulator() {
    bc_box(73, 1, 100, 4, WHITE, BLACK, "Аккумулятор", RED, BLACK);
    mt_gotoXY(2, 74);

    int acc;
    sc_accumulatorGet(&acc);

    printf(WHITE_TEXT BLACK_BG);
    printf("sc: %04X    hex: %04X\n", acc, acc & 0x7FFF);
    mt_setdefaultcolor();
}
// Функция для отображения счетчика команд
void printCounters() {
    bc_box(73, 7, 100, 4, WHITE, BLACK, "Счетчик команд", RED, BLACK);
    mt_gotoXY(5, 74);

    int ic;
    sc_icounterGet(&ic);

    printf(WHITE_TEXT BLACK_BG);
    printf("T:00          IC:%04X\n", ic & 0x7FFF);
    mt_setdefaultcolor();
}


// Функция для отображения регистра флагов
void printFlags() {
    bc_box(100, 1, 128, 4, WHITE, BLACK, "Регистр флагов", RED, BLACK);
    mt_gotoXY(2, 104);

    int p, zero, m = 0, t, e;
    sc_regGet(FLAG_OVERFLOW, &p);
    sc_regGet(FLAG_DIVISION_BY_ZERO, &zero);
    sc_regGet(FLAG_MEMORY_ERROR, &m);
    sc_regGet(FLAG_INVALID_COMMAND, &t);
    sc_regGet(FLAG_IGNORE_CLOCK, &e);

    printf(WHITE_TEXT BLACK_BG);
    printf("%c   %c   %c   %c   %c\n",
           p ? 'P' : '_', zero ? '0' : '_', m ? 'M' : '_', t ? 'T' : '_', e ? 'E' : '_');
    mt_setdefaultcolor();
}

// Функция для отображения панели "Команда"
void printCommandPanel() {
    bc_box(100, 7, 128, 4, WHITE, BLACK, "Команда", RED, BLACK);
    mt_gotoXY(5, 104);

    int value;
    sc_memoryGet(0, &value);

    int sign, command, operand;
    if (sc_commandDecode(value, &sign, &command, &operand) == 0) {
        printf(WHITE_TEXT BLACK_BG);
        printf("      %c %02X : %02X\n", sign ? '-' : '+', command, operand);
    } else {
        printf(RED_TEXT BLACK_BG "Неверная команда\n");
    }
    mt_setdefaultcolor();
    mt_gotoXY(30, 1);
}


void in_out(int addresses[5]) {
    // Рисуем рамку для блока IN--OUT
    bc_box(78, 19, 90, 26, WHITE, BLACK, "IN- -OUT", GREEN, WHITE);

    // Перемещаем курсор в начальную позицию для вывода данных
    mt_gotoXY(20, 79);

    // Выводим адреса и значения
    for (int i = 0; i < 5; i++) {
        int address = addresses[i];
        if (address < 0 || address >= MEMORY_SIZE) {
            printf("Адрес %02X недопустим\n", address);
            continue;
        }

        int16_t value = (int16_t)(memory[address] & 0xFFFF);
        char sign = (value & 0x8000) ? '-' : '+';

        // Выводим левую границу и данные
        printf(BLACK_BG "%02X> %c%04X " RESET_COLORS "\n",
               address, sign, value & 0x7FFF);

        // Перемещаем курсор на следующую строку
        mt_gotoXY(20 + i + 1, 79);
    }
}
void printDecodedCommand(int value) {
    int sign, command, operand;
    sc_commandDecode(value, &sign, &command, &operand);
    
    printf("Decoded command:\n");
    printf("Sign: %s\n", sign ? "-" : "+");
    printf("Command: %d (0x%X)\n", command, command);
    printf("Operand: %d (0x%X)\n", operand, operand);
}




void printBigCell(int address, int bigchars[18][ARR_SIZE]) {
    int value = 0;
    int sign = 0;
    int command = 0;
    int operand = 0;

    // Отрисовка рамки
    bc_box(73, 7, 128, 19, WHITE, BLACK, "Редактируемая ячейка (увеличено)", RED, WHITE);
    
    // Получение значения из памяти
    sc_memoryGet(address, &value);
    sc_commandDecode(value, &sign, &command, &operand);

    // Вывод знака (+/-)
    if (sign == 1) {
        bc_printbigchar(bigchars[17], 75, 9, WHITE, BLACK); // '-'
    } else {
        bc_printbigchar(bigchars[16], 75, 9, WHITE, BLACK); // '+'
    }
          

    // Разбиение command и operand на полубайты
    int command1 = command >> 4;
    command = command & 0x0F;
    int operand1 = operand >> 4;
    operand = operand & 0x0F;

    // Вывод command и operand
    bc_printbigchar (bigchars[command1], 85, 9, WHITE, BLACK);
    bc_printbigchar (bigchars[command], 96, 9, WHITE, BLACK);
    bc_printbigchar (bigchars[operand1], 107, 9, WHITE, BLACK);
    bc_printbigchar (bigchars[operand], 118, 9, WHITE, BLACK);

    // Вывод номера ячейки
    char buf[100];
    mt_gotoXY(17, 75);
    sprintf(buf, "\033[0;%dmНомер редактируемой ячейки: %d", Fblue, address);
    write(1, buf, strlen(buf));
}
