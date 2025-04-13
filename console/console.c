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
            // -7F7F: знак = 1, opcode = 0x7F, operand = 0x7F
            value = (0 << 14) | (0 << 7) | 1;
        } 
        else if (i == 1) {
            // -7F7E: знак = 1, opcode = 0x7F, operand = 0x7E
            value = (1 << 14) | (0x7F << 7) | 0x7F;
        }
        else if (i >= 2 && i <= 9) {
            // Генерация случайных значений для ячеек 2-9
            int sign = rand() % 2;       // 0 или 1 (знак)
            int opcode = rand() % 0x80;  // 0..127 (код операции)
            int operand = rand() % 0x80; // 0..127 (операнд)
            
            value = (sign << 14) | (opcode << 7) | operand;
        }
        else {
            // Все остальные ячейки (начиная с 10) заполняем нулями
            value = 0;
        }

        sc_memorySet(i, value);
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
    int bigchars[18][2];
    
    

    FILE *f = fopen ("font.bin", "rb");
    if (f == NULL)
      {
        printf ("failed to open file\n");
        exit (EXIT_FAILURE);
      }
    fread (bigchars, sizeof (int), 18 * SIZE, f);
    fclose (f);
    // Отображение памяти
    printMemoryHex();
    printBigCell (1, bigchars);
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