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

    if ((value & ~0x7FFF) && !(value & 0x4000))  // если установлены биты выше 14 и знак не выставлен — ошибка
        return -1;

    memory[address] = value;
    update_cache(address, value); // сохраняем значение как есть, включая бит 14
    addAddressToHistory(address);
    return 0;
}


// Чтение значения из памяти
int sc_memoryGet(int address, int *value)
{
    if (address < 0 || address >= MEMORY_SIZE || value == NULL)
        return -1;

    *value = memory[address];
    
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
