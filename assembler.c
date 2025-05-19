#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MEM_SIZE 128

typedef struct {
    int addr;
    char mnemonic[10];
    int operand;
} Instruction;

int translate_asm(const char* filename, const char* outfile) {
    FILE* asm_file = fopen(filename, "r");
    if (!asm_file) {
        printf("Ошибка открытия файла %s\n", filename);
        return -1;
    }

    Instruction program[MEM_SIZE] = {0};
    unsigned short mem[MEM_SIZE] = {0};
    int line_count = 0;

    // Парсинг исходного кода
    char line[100];
    while (fgets(line, sizeof(line), asm_file)) {
        // Удаляем комментарии и лишние пробелы
        char* comment = strchr(line, ';');
        if (comment) *comment = '\0';
        
        // Удаляем переводы строк
        line[strcspn(line, "\n\r")] = '\0';
        
        // Пропускаем пустые строки
        if (strspn(line, " \t") == strlen(line)) continue;

        Instruction instr = {0};
        char* token = strtok(line, " \t");
        
        if (!token) continue; // Пустая строка
        
        // Парсим адрес
        instr.addr = atoi(token);
        
        // Парсим мнемонику
        token = strtok(NULL, " \t");
        if (!token) {
            printf("Ошибка: отсутствует мнемоника в строке '%s'\n", line);
            continue;
        }
        strncpy(instr.mnemonic, token, sizeof(instr.mnemonic)-1);
        
        // Парсим операнд (если есть)
        token = strtok(NULL, " \t");
        if (token) {
            if (strcmp(instr.mnemonic, "=") == 0) {
                // Формат "[адрес] = [значение]"
                strcpy(instr.mnemonic, "DATA");
                instr.operand = atoi(token);
            } else {
                // Обычная инструкция с операндом
                instr.operand = atoi(token);
            }
        } else {
            // Инструкция без операнда
            instr.operand = 0;
        }

        if (instr.addr < 0 || instr.addr >= MEM_SIZE) {
            printf("Неверный адрес: %d\n", instr.addr);
            continue;
        }

        program[line_count++] = instr;
    }
    fclose(asm_file);

    // Трансляция в машинный код
    for (int i = 0; i < line_count; i++) {
        unsigned short opcode = 0;
        unsigned short operand = program[i].operand & 0x7F;  // 7 бит под операнд

        if (strcmp(program[i].mnemonic, "NOP") == 0) opcode = 0x00;
        else if (strcmp(program[i].mnemonic, "CPUINFO") == 0) opcode = 0x01;
        else if (strcmp(program[i].mnemonic, "READ") == 0) opcode = 0x0A;
        else if (strcmp(program[i].mnemonic, "WRITE") == 0) opcode = 0x0B;
        else if (strcmp(program[i].mnemonic, "LOAD") == 0) opcode = 0x14;
        else if (strcmp(program[i].mnemonic, "STORE") == 0) opcode = 0x15;
        else if (strcmp(program[i].mnemonic, "ADD") == 0) opcode = 0x1E;
        else if (strcmp(program[i].mnemonic, "SUB") == 0) opcode = 0x1F;
        else if (strcmp(program[i].mnemonic, "DIVIDE") == 0) opcode = 0x20;
        else if (strcmp(program[i].mnemonic, "MUL") == 0) opcode = 0x21;
        else if (strcmp(program[i].mnemonic, "JUMP") == 0) opcode = 0x28;
        else if (strcmp(program[i].mnemonic, "JNEG") == 0) opcode = 0x29;
        else if (strcmp(program[i].mnemonic, "JZ") == 0) opcode = 0x2A;
        else if (strcmp(program[i].mnemonic, "HALT") == 0) opcode = 0x2B;
        else if (strcmp(program[i].mnemonic, "DATA") == 0) {
            mem[program[i].addr] = program[i].operand & 0x7FFF;
            continue;
        } else {
            printf("Неизвестная команда: '%s' по адресу %d\n", program[i].mnemonic, program[i].addr);
            continue;
        }

        mem[program[i].addr] = (opcode << 7) | operand;
    }

    // Запись в бинарный файл
    FILE* bin_file = fopen(outfile, "wb");
    if (!bin_file) {
        printf("Ошибка создания файла %s\n", outfile);
        return -1;
    }

    // Сигнатура формата
    fputc(0xAC, bin_file);
    fputc(0xDC, bin_file);

    // Записываем память
    for (int i = 0; i < MEM_SIZE; i++) {
        fputc((mem[i] >> 8) & 0xFF, bin_file);  // Старший байт
        fputc(mem[i] & 0xFF, bin_file);         // Младший байт
    }

    // Аккумулятор (2 нулевых байта)
    fputc(0, bin_file);
    fputc(0, bin_file);

    fclose(bin_file);
    return 0;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        printf("Использование: %s input.asm output.bin\n", argv[0]);
        return 1;
    }
    return translate_asm(argv[1], argv[2]);
}