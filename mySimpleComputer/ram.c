#include "../include/mySimpleComputer.h"

// Инициализация памяти
int sc_memoryInit(void)
{
    for (int i = 0; i < 128; i++)
    {
        memory[i] = 0;
    }
    return 0;
}


// Запись значения в память
int sc_memorySet(int address, int value)
{
    if (address < 0 || address >= MEMORY_SIZE)
        return -1;

    // Проверка: значение не должен превышать 15 бит (максимум 0x7FFF)
    if ((value & ~0x7FFF) != 0 && (value & ~0xBFFF) != 0)  // учитываем знак в 14 бите
        return -1;

    memory[address] = value & 0x7FFF; // сохраняем только 15 младших битов
    return 0;
}

// Чтение значения из памяти
int sc_memoryGet(int address, int *value)
{
    if (address < 0 || address >= MEMORY_SIZE || value == NULL)
        return -1;

    int raw = memory[address];

    // Проверка знака — если бит 14 установлен, это отрицательное значение
    if (raw & (1 << 14)) {
        *value = raw | 0x8000; // устанавливаем знаковый бит (бит 15) для int
    } else {
        *value = raw & 0x7FFF; // просто обнуляем старший бит
    }

    return 0;
}


// Сохранение памяти в файл
int sc_memorySave(const char *filename)
{
    if (filename == NULL)
        return -1;

    FILE *file = fopen(filename, "wb");
    if (file == NULL)
        return -1;

    for (int i = 0; i < MEMORY_SIZE; i++)
    {
        int value = memory[i] & 0x7FFF; // Сохраняем только 15 младших битов
        if (fwrite(&value, sizeof(int), 1, file) != 1)
        {
            fclose(file);
            return -1;
        }
    }

    fclose(file);
    return 0;
}

// Загрузка памяти из файла
int sc_memoryLoad(const char *filename)
{
    if (filename == NULL)
        return -1;

    FILE *file = fopen(filename, "rb");
    if (file == NULL)
        return -1;

    int temp;
    for (int i = 0; i < MEMORY_SIZE; i++)
    {
        if (fread(&temp, sizeof(int), 1, file) != 1)
        {
            fclose(file);
            return -1;
        }

        // Сохраняем только 15-битное значение
        memory[i] = temp & 0x7FFF;
    }

    fclose(file);
    return 0;
}
