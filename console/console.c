#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../include/mySimpleComputer.h"
#include "../include/myTerm.h"
#define MEMORY_MAX_SIZE MEMORY_SIZE

// Функция для заполнения памяти случайными значениями
#include "../include/mySimpleComputer.h"

void fillMemoryWithRandomValues(int count) {
    srand(time(NULL)); // Инициализация генератора случайных чисел

    for (int i = 0; i < count && i < MEMORY_SIZE; i++) {
        int value;

        if (i == 0) {
            // +1 → sign = 0, opcode = 0, operand = 1
            value = (0 << 14) | (0 << 7) | 1;
        } else if (i == 1) {
            // -1 → sign = 1, opcode = 0, operand = 1
            value = (1 << 14) | (0 << 7) | 1;
        } else if (i < 10) {
            // Генерация случайных значений с учетом знака, кода операции и операнда
            int sign = rand() % 2;             // 0 или 1 (для знака)
            int opcode = rand() % 128;         // 7 бит (код операции)
            int operand = rand() % 128;        // 7 бит (операнд)

            // Если знак 1, генерируем отрицательное число
            value = (sign << 14) | (opcode << 7) | operand;
        } else {
            value = 0; // Остальная память — нули
        }

        // Записываем значение в память
        sc_memorySet(i, value);
    }
}


// Функция для вывода содержимого памяти с корректным отображением знака
void printMemory() {
    for (int i = 0; i < MEMORY_SIZE; i++) {
        int value;
        sc_memoryGet(i, &value);

        // Если старший бит установлен, значение отрицательное
        if (value & 0x8000) {
            // Переводим число в отрицательное представление
            printf("Ячейка %d: -%04X\n", i, (value & 0x7FFF)); // Выводим как отрицательное
        } else {
            printf("Ячейка %d: +%04X\n", i, value); // Выводим как положительное
        }
    }
}



int main() {
    // Очищаем экран
    mt_clrscr();

    // Инициализация памяти
    sc_memoryInit();

    // Заполнение памяти случайными значениями
    fillMemoryWithRandomValues(MEMORY_MAX_SIZE);

    // Установка флагов
    sc_regSet(FLAG_INVALID_COMMAND, 1);
    sc_regSet(FLAG_IGNORE_CLOCK, 1);

    // Установка аккумулятора
    sc_accumulatorSet(500);

    // Отображение памяти
    printMemoryHex();

    // Отображение редактируемой ячейки (первой ячейки)
    printEditableCell();

    // Отображение аккумулятора
    printAccumulator();

    // Отображение регистра флагов
    printFlags();

    // Отображение счетчика команд
    printCounters();

    // Читаем значения из памяти для вывода IN-OUT
    int addresses[5] = {0x00, 0x020, 0x039, 0x040, 0x057};
    in_out(addresses);

    // Отображение панели "Команда"
    printCommandPanel();

    return 0;
}