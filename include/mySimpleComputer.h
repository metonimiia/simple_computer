#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <sys/time.h>
#include "../include/myTerm.h"
// Память
#define MEMORY_SIZE 128
#define MEMORY_MAX_SIZE MEMORY_SIZE
extern int memory[MEMORY_SIZE];
extern int instruction_counter;

//Рамки
#define BOXCHAR_REC "a"
#define BOXCHAR_BR "j"
#define BOXCHAR_BL "m"
#define BOXCHAR_TR "k"
#define BOXCHAR_TL "l"
#define BOXCHAR_VERT "x"
#define BOXCHAR_HOR "q"

#define BYTE 8
#define SIZE 2

int sc_memoryInit (void);
int sc_memorySet (int address, int value);
int sc_memoryGet (int address, int *value);
int sc_memorySave (const char *filename);
int sc_memoryLoad (const char *filename);

// Регистры
#define FLAG_OVERFLOW 0x1
#define FLAG_DIVISION_BY_ZERO 0x2
#define FLAG_MEMORY_ERROR 0x4
#define FLAG_INVALID_COMMAND 0x8
#define FLAG_IGNORE_CLOCK 0x10

int sc_regInit (void);
int sc_regSet (int reg, int value);
int sc_regGet (int reg, int *value);
int sc_accumulatorInit (void);
int sc_accumulatorSet (int value);
int sc_accumulatorGet (int *value);
int sc_icounterInit (void);
int sc_icounterSet (int value);
int sc_icounterGet (int *value);

// Управление командами
#define COMMAND_MASK 0x7F
#define OPERAND_MASK 0x7F
#define SIGN_MASK 0x80

int sc_commandEncode (int sign, int command, int operand, int *value);
int sc_commandDecode (int value, int *sign, int *command, int *operand);
int sc_commandValidate (int command);
int is_valid_command(int command);
int ALU(int command, int operand, int ic);

void printCell(int address, enum colors fg, enum colors bg);
void printTerm(int address, int input);
void printCommand(void);
void printFlags (void);
void printDecodedCommand (int value);
void printAccumulator (void);
void printCounters (void);
// Добавьте эти прототипы
void printMemoryHex(void);
void printEditableCell(void);
void printCommandPanel(void);
void in_out();
void startTimer(void);
void stopTimer(void);
void CU(void);
