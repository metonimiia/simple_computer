/*
5. Как использовать:
Скомпилируйте транслятор:

bash
gcc assembler.c -o assembler
Создайте бинарный файл из ассемблера:

bash
./assembler example.asm example.bin
В вашей программе нажмите L и введите example.bin
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MEM_SIZE 128

typedef struct {
    int addr;
    char mnemonic[10];
    int operand;
    char comment[50];
} Instruction;

int translate_asm(const char* filename, const char* outfile) {
    FILE* asm_file = fopen(filename, "r");
    if (!asm_file) {
        printf("Ошибка открытия файла %s\n", filename);
        return -1;
    }

    Instruction program[MEM_SIZE] = {0};
    int mem[MEM_SIZE] = {0};
    int line_count = 0;

    // Парсинг исходного кода
    char line[100];
    while (fgets(line, sizeof(line), asm_file)) {
        if (line[0] == ';' || line[0] == '\n') continue;

        Instruction instr;
        char* pos = strchr(line, ';');
        if (pos) *pos = '\0';

        if (sscanf(line, "%d %s %d", &instr.addr, instr.mnemonic, &instr.operand) < 2) {
            if (sscanf(line, "%d = %d", &instr.addr, &instr.operand) == 2) {
                strcpy(instr.mnemonic, "DATA");
            } else {
                continue;
            }
        }

        program[line_count++] = instr;
    }
    fclose(asm_file);

    // Трансляция в машинный код
    for (int i = 0; i < line_count; i++) {
        int opcode = 0;
        int operand = program[i].operand;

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
            mem[program[i].addr] = operand & 0x7FFF;
            continue;
        }

        mem[program[i].addr] = (opcode << 7) | (operand & 0x7F);
    }

    // Запись в бинарный файл
    FILE* bin_file = fopen(outfile, "wb");
    if (!bin_file) {
        printf("Ошибка создания файла %s\n", outfile);
        return -1;
    }

    // Сигнатура
    fputc(0xAC, bin_file);
    fputc(0xDC, bin_file);

    // Память
    for (int i = 0; i < MEM_SIZE; i++) {
        fputc((mem[i] >> 8) & 0xFF, bin_file);
        fputc(mem[i] & 0xFF, bin_file);
    }

    // Аккумулятор (0 по умолчанию)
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