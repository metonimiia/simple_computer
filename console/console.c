#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <sys/io.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include "../include/myTerm.h"
#include "../include/mySimpleComputer.h"
#include "../include/bc_chars.h"
#include "../include/myReadKey.h"

#define INPUTCELL 0
#define INPUTACCUM 1
#define INPUTICOUNTER 2
#define MEMORY_MAX_SIZE MEMORY_SIZE
#define RED_TEXT "\x1b[31m"
#define GREEN_TEXT "\x1b[32m"
#define WHITE_BG "\x1b[47m"
#define WHITE_TEXT "\x1b[37m"
#define BLACK_BG "\x1b[40m"
#define RESET_COLORS "\x1b[0m"
#define MEMORY_ROWS 10
#define MEMORY_COLS 10
#define CACHE_HISTORY_SIZE 5

typedef struct {
    int valid[MEMORY_ROWS]; // 1, если строка изменена
    int data[MEMORY_ROWS][MEMORY_COLS];
} L1Cache;

L1Cache cache;
int last_changed_rows[CACHE_HISTORY_SIZE] = { -1, -1, -1, -1, -1 };

int selected = 0;
int running = 1;
int interactive_mode = 1;
int auto_run = 0;
extern int bigchars[18][2];
int memory[MEMORY_SIZE];
int accumulator = 0;
int last_addresses[5] = {0x00, 0x01, 0x02, 0x03, 0x04};
char io_buffer[100] = {0};

void loadFont() {
    FILE *f = fopen("font.bin", "rb");
    if (f) {
        fread(bigchars, sizeof(int), 18*2, f);
        fclose(f);
    } else {
        printf("Can't open font file\n");
        exit(EXIT_FAILURE);
    }
}

void initMemory(int count) {
    
    
    // Заполняем память тестовыми значениями
    srand(time(NULL));
    for (int i = 0; i < count && i < MEMORY_SIZE; i++) {
        int value;

        if (i == 0) {
            // -7F7F: знак = 1, opcode = 0x7F, operand = 0x7F
            value = (1 << 14) | (0 << 7) | 1;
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
        update_cache(i);
    }

}

int T= 0;

void printCounters() {
    bc_box(73, 7, 100, 4, WHITE, BLACK, "Счетчик команд", RED, BLACK);
    mt_gotoXY(5, 74);

    int ic;
    sc_icounterGet(&ic);

    printf(WHITE_TEXT BLACK_BG);
    printf("T:%02d          IC:%04X\n", auto_run ? T : T, ic);
    mt_setdefaultcolor();
}

void drawInterface() {
    mt_clrscr();
    //bc_box(1, 19, 78, 26, WHITE, BLACK, "Кэш-память", GREEN, WHITE);
    bc_box(93, 19, 128, 26, WHITE, BLACK, "Клавиши", GREEN, WHITE);
    
    mt_gotoXY(20, 95);
    printf("l - load  s - save i - reset");
    mt_gotoXY(21, 95);
    printf("r - run/stop  t - step");
    mt_gotoXY(22, 95);
    printf("ESC - выход");
    mt_gotoXY(23, 95);
    printf("F5 - accumulator");
    mt_gotoXY(24, 95);
    printf("F6 - instruction counter");
    
}

void printMemoryHex() {
    bc_box(1, 1, 73, 16, WHITE, BLACK, "Оперативная память", RED, BLACK);
    mt_gotoXY(2, 2);

    for (int i = 0; i < MEMORY_SIZE; i++) {
        int val = memory[i];
        int sign, command, operand;
        char buf[7] = "??????";

        if (sc_commandDecode(val, &sign, &command, &operand) == 0) {
            snprintf(buf, sizeof(buf), "%c%02X%02X", sign ? '-' : '+', command, operand);
        } else {
            // Невалидная команда
            snprintf(buf, sizeof(buf), " ????");
        }


        if (i == selected) {
            mt_setfgcolor(RED);
            mt_setbgcolor(WHITE);
        } else {
            mt_setfgcolor(WHITE);
            mt_setbgcolor(BLACK);
        }

        printf("%s  ", buf);
        mt_setdefaultcolor();

        if ((i + 1) % 10 == 0 && i != 0) {
            int row = 2 + (i + 1) / 10;
            mt_gotoXY(row, 2);
        }
    }
}

void printEditableCell() {
    bc_box(1, 16, 73, 19, WHITE, BLACK, "Редактируемая ячейка (формат)", RED, WHITE);
    mt_gotoXY(17, 2);

    uint16_t raw_value = memory[selected] & 0x7FFF;
    int is_negative = memory[selected] & 0x4000;
    int decimal_value = is_negative ? -((~raw_value & 0x3FFF) + 1) : raw_value;

    printf(WHITE_TEXT BLACK_BG);
    printf("dec: %6d  | ", decimal_value);
    printf("oct: %6o  | ", memory[selected] & 0x7FFF);
    printf("hex: %04X   | ", memory[selected] & 0x7FFF);
    printf("bin: ");
    for (int i = 14; i >= 0; i--) {
        printf("%d", (memory[selected] >> i) & 1);
    }
    printf(RESET_COLORS "\n");
}

void printCommandPanel() {
    bc_box(100, 7, 128, 4, WHITE, BLACK, "Команда", RED, BLACK);
    mt_gotoXY(5, 104);

    int value;
    sc_memoryGet(selected, &value);

    int sign, command, operand;
    if (sc_commandDecode(value, &sign, &command, &operand) == 0) {
        if (command >= 0x00 && command <= 0x4C) {
            printf(WHITE_TEXT BLACK_BG);
            printf("      %c %02X : %02X\n", sign ? '-' : '+', command, operand);
        } else {
            printf(RED_TEXT BLACK_BG);
            printf("     !%c %02X : %02X\n", sign ? '-' : '+', command, operand);
        }
    } else {
        printf(RED_TEXT BLACK_BG "Неверная команда\n");
    }
    mt_setdefaultcolor();
}

void printFlags() {
    for (int addr = 0; addr < MEMORY_SIZE; addr++) {
        int value;
        sc_memoryGet(addr, &value);
        int sign, command, operand;
        if (sc_commandDecode(value, &sign, &command, &operand) == 0) {
            if (!is_valid_command(command)) {
                sc_regSet(FLAG_INVALID_COMMAND, 1);
                break;
            }
        }
    }
    bc_box(100, 1, 128, 4, WHITE, BLACK, "Регистр флагов", RED, BLACK);
    mt_gotoXY(2, 104);

    int p, zero, m = 0, t, e;
    sc_regGet(FLAG_OVERFLOW, &p);
    sc_regGet(FLAG_DIVISION_BY_ZERO, &zero);
    sc_regGet(FLAG_MEMORY_ERROR, &m);
    sc_regGet(FLAG_IGNORE_CLOCK, &t);
    sc_regGet(FLAG_INVALID_COMMAND, &e);

    printf(WHITE_TEXT BLACK_BG);
    printf("%c   %c   %c   %c   %c\n",
           p ? 'P' : '_', zero ? '0' : '_', m ? 'M' : '_', t ? 'T' : '_', e ? 'E' : '_');
    mt_setdefaultcolor();
}


int is_valid_command(int command) {
    // Список допустимых команд
    const int valid_commands[] = {
        0x00, 0x01,
        0x0A, 0x0B, 0x14, 0x15, 0x1E, 0x1F,
        0x20, 0x21, 0x28, 0x29, 0x2A, 0x2B,
        0x33, 0x34, 0x35, 0x36, 0x37, 0x38,
        0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E,
        0x3F, 0x40, 0x41, 0x42, 0x43, 0x44,
        0x45, 0x46, 0x47, 0x48, 0x49, 0x4A,
        0x4B, 0x4C
    };
    const int num_valid = sizeof(valid_commands) / sizeof(valid_commands[0]);

    // Проверяем, есть ли команда в списке допустимых
    for (int i = 0; i < num_valid; i++) {
        if (command == valid_commands[i]) {
            return 1;
        }
    }
    
    return 0;
}


// Функция для отображения аккумулятора
void printAccumulator() {
    bc_box(73, 1, 100, 4, WHITE, BLACK, "Аккумулятор", RED, BLACK);
    mt_gotoXY(2, 74);

    printf(WHITE_TEXT BLACK_BG);

    int sign, command, operand;
    if (sc_commandDecode(accumulator, &sign, &command, &operand) == 0) {
        printf("sc: %c%02X%02X  ", sign ? '-' : '+', command, operand);
    } else {
        printf("sc:  ????  ");
    }
    printf("hex: %04X ", accumulator & 0x7FFF);

    mt_setdefaultcolor();
}

int last_changed_addresses[5] = {-1, -1, -1, -1, -1};  // Изначально пусто
int last_changed_index = 0;  // Текущая позиция для записи

void addAddressToHistory(int address) {
    // Проверяем, что адрес валидный
    if (address < 0 || address >= MEMORY_SIZE) return;

    // Сдвигаем старые записи вниз (освобождаем место для нового)
    for (int i = 5; i > 0; i--) {
        last_changed_addresses[i] = last_changed_addresses[i - 1];
    }

    // Добавляем новый адрес в начало
    last_changed_addresses[0] = address;
}

void in_out() {
    bc_box(79, 19, 93, 26, WHITE, BLACK, "IN--OUT", GREEN, WHITE);

    for (int i = 0; i < 6; i++) {
        int address = last_changed_addresses[i];
        mt_gotoXY(20 + i, 80);  // y=21+i, x=79 (внутри рамки)

        if (address == -1) {
            printf(BLACK_BG "         " RESET_COLORS);
            continue;
        }

        int value = memory[address];
        int sign = (value >> 14) & 1;
        int command = (value >> 7) & 0x7F;
        int operand = value & 0x7F;

        printf(BLACK_BG "%02d> %c%02X%02X " RESET_COLORS, 
               address, 
               sign ? '-' : '+', 
               command, 
               operand);
    }
}


void printBigCell(int bigchars[18][2]) {
    int value = 0, sign = 0, command = 0, operand = 0;
    sc_memoryGet(selected, &value);
    sc_commandDecode(value, &sign, &command, &operand);

    bc_box(73, 7, 128, 19, WHITE, BLACK, "Редактируемая ячейка (увеличено)", RED, WHITE);
    
    bc_printbigchar(bigchars[sign ? 17 : 16], 75, 9, WHITE, BLACK);
    
    int command1 = command >> 4;
    command &= 0x0F;
    int operand1 = operand >> 4;
    operand &= 0x0F;

    bc_printbigchar(bigchars[command1], 85, 9, WHITE, BLACK);
    bc_printbigchar(bigchars[command], 96, 9, WHITE, BLACK);
    bc_printbigchar(bigchars[operand1], 107, 9, WHITE, BLACK);
    bc_printbigchar(bigchars[operand], 118, 9, WHITE, BLACK);

    char buf[100];
    mt_gotoXY(17, 75);
    write(1, "\033[K", 3);
    sprintf(buf, "\033[0;%dmНомер ячейки: %d", Fblue, selected);
    write(1, buf, strlen(buf));
}

void inPlaceInput(int type) {
    int value = 0, row, col;
    
    if (type == INPUTCELL) {
        row = 2 + selected / 10;
        col = 2 + (selected % 10) * 7;
        sc_memoryGet(selected, &value);
    } 
    else if (type == INPUTACCUM) {
        row = 2;
        col = 78;
        sc_accumulatorSet(value);
    }
 
    else if (type == INPUTICOUNTER) {
        row = 5;
        col = 69;
        sc_icounterGet(&value);
    }
    
    mt_setcursorvisible(1);
    mt_gotoXY(row, col);
    printf("     ");
    mt_gotoXY(row, col);

    if (rk_readvalue(&value, 10)) {
        mt_setcursorvisible(0);
        sc_regSet(FLAG_OVERFLOW, 0);
        return;
    }

    if (type == INPUTCELL) sc_memorySet(selected, value);
    else if (type == INPUTACCUM) accumulator = value & 0x7FFF;
    else if (type == INPUTICOUNTER) sc_icounterSet(value);
    
    mt_setcursorvisible(0);
}


void memorySave() {
    char filename[128] = {0};
    mt_gotoXY(27, 3);
    printf("Введите имя файла для сохранения: ");
    
    mt_setcursorvisible(1);
    rk_mytermsave();
    rk_mytermregime(1, 1, 1, 1, 0);
    
    // Чтение имени файла
    int len = read(STDIN_FILENO, filename, 127);
    if (len <= 0) {
        rk_mytermrestore();
        mt_setcursorvisible(0);
        return;
    }
    filename[len-1] = '\0'; // Удаляем \n

    FILE *file = fopen(filename, "wb");
    if (!file) {
        sc_regSet(FLAG_MEMORY_ERROR, 0);
        rk_mytermrestore();
        mt_setcursorvisible(0);
        return;
    }

    // Сигнатура формата
    uint8_t signature[] = {0xAC, 0xDC};
    fwrite(signature, sizeof(signature), 1, file);

    // Сохранение памяти (в big-endian)
    for (int i = 0; i < MEMORY_SIZE; i++) {
        uint16_t word = memory[i] & 0x7FFF; // Оставляем только 15 бит
        uint8_t bytes[2] = {(word >> 8) & 0xFF, word & 0xFF};
        fwrite(bytes, sizeof(bytes), 1, file);
    }

    // Сохранение аккумулятора
    uint16_t acc = accumulator & 0x7FFF;
    uint8_t acc_bytes[2] = {(acc >> 8) & 0xFF, acc & 0xFF};
    fwrite(acc_bytes, sizeof(acc_bytes), 1, file);

    fclose(file);

    rk_mytermrestore();
    mt_setcursorvisible(0);
    mt_gotoXY(27, 3);
    printf("%-50s", "Файл успешно сохранен");
}

void memoryLoad() {
    char filename[128] = {0};
    mt_gotoXY(29, 3);
    printf("Введите имя файла для загрузки: ");

    mt_setcursorvisible(1);
    rk_mytermsave();
    rk_mytermregime(1, 1, 1, 1, 0);

    // Чтение имени файла
    int len = read(STDIN_FILENO, filename, 127);
    if (len <= 0) {
        rk_mytermrestore();
        mt_setcursorvisible(0);
        return;
    }
    filename[len-1] = '\0'; // Удаляем \n

    FILE *file = fopen(filename, "rb");
    if (!file) {
        sc_regSet(FLAG_MEMORY_ERROR, 0);
        rk_mytermrestore();
        mt_setcursorvisible(0);
        return;
    }

    // Проверка сигнатуры
    uint8_t signature[2];
    if (fread(signature, sizeof(signature), 1, file) != 1 || 
        signature[0] != 0xAC || signature[1] != 0xDC) {
        sc_regSet(FLAG_MEMORY_ERROR, 0);
        fclose(file);
        rk_mytermrestore();
        mt_setcursorvisible(0);
        return;
    }

    // Чтение памяти
    for (int i = 0; i < MEMORY_SIZE; i++) {
        uint8_t bytes[2];
        if (fread(bytes, sizeof(bytes), 1, file) != 1) {
            //sc_regSet(FLAG_MEMORY_ERROR, 1);
            fclose(file);
            rk_mytermrestore();
            mt_setcursorvisible(0);
            return;
        }
        memory[i] = (bytes[0] << 8) | bytes[1];
    }

    // Чтение аккумулятора
    uint8_t acc_bytes[2];
    if (fread(acc_bytes, sizeof(acc_bytes), 1, file) != 1) {
       // sc_regSet(FLAG_MEMORY_ERROR, 1);
        fclose(file);
        rk_mytermrestore();
        mt_setcursorvisible(0);
        return;
    }
    accumulator = (acc_bytes[0] << 8) | acc_bytes[1];

    fclose(file);

    // Обновление интерфейса
    cache_init();
    sc_regSet(FLAG_MEMORY_ERROR, 0);
    sc_icounterSet(0);
    selected = 0;

    rk_mytermrestore();
    mt_setcursorvisible(0);
    mt_gotoXY(29, 3);
    printf("%-50s", "Файл успешно загружен");
}

void updateDisplay() {
    printMemoryHex();
    printCache();
    printEditableCell();
    printAccumulator();
    printCounters();
    printFlags();
    printCommandPanel();
    printBigCell(bigchars);
    in_out();
}

int ALU(int command, int operand,int ic) {
    if (operand < 0 || operand >= MEMORY_SIZE) {
        sc_regSet(FLAG_MEMORY_ERROR, 1);
        return -1;
    }

    int value;
    sc_memoryGet(operand, &value);
    int p=0x1;

    switch (command) {

        case 0x00://NOP
            break;
    
        case 0x01://CPUINFO
        {
            mt_gotoXY(26,1);
            printf("Овчаров, Мелентьев, Провкин, ИА-332");
            fflush(stdout);
            break;
        }

        case 0x0A://WRITE
        {
            mt_gotoXY(29, 1);
            printf("Введите значение для ячейки %02d: ", operand);
            fflush(stdout);
            
            int input_val;
            if (rk_readvalue(&input_val, 10) == 0) {
                sc_memorySet(operand, input_val & 0x7FFF);
                update_cache(operand);
            }
            mt_gotoXY(29, 1);
            printf("%*s", 50, " ");
            break;
        }

         case 0x0B://READ
        {
            mt_gotoXY(27, 1);
            int sign, cmd, op;
            if (sc_commandDecode(value, &sign, &cmd, &op) == 0) {
                printf("Ячейка %02d: %c%02X%02X          ", operand, sign ? '-' : '+', cmd, op);
            } else {
                printf("Ячейка %02d: ????          ", operand);
            }
            fflush(stdout);
            break;
        }

        case 0x14://LOAD
        {
            accumulator = value & 0x7FFF;
            break;
        }

        case 0x15://STORE
        {
            sc_memorySet(operand, accumulator);
            update_cache(operand);
            break;
        }

        case 0x1E://ADD
        {
            int result = accumulator + value;
            if (result > 0x7FFF || result < -0x7FFF) {
                sc_regSet(FLAG_OVERFLOW, 1);
                return -1;
            }
            accumulator = result & 0x7FFF;
            break;
        }
        
        case 0x1F: // SUB
        {
            int mem_value;
            if (sc_memoryGet(operand, &mem_value) != 0) {
                return -1;
            }
            
            // Получаем значения без знака
            int acc_val = accumulator & 0x3FFF;
            int mem_val = mem_value & 0x3FFF;
            
            // Учитываем знаки
            if (accumulator & 0x4000) acc_val = -acc_val;
            if (mem_value & 0x4000) mem_val = -mem_val;
            
            // Выполняем вычитание
            int result = acc_val - mem_val;
            
            // Проверка на переполнение 15-бит (один бит под знак)
            if (result > 0x3FFF || result < -0x3FFF) {
                sc_regSet(FLAG_OVERFLOW, 1);
                return -1;
            }
            
            // Формируем результат с учетом знака
            if (result < 0) {
                accumulator = (1 << 14) | (-result & 0x3FFF);
            } else {
                accumulator = result & 0x3FFF;
            }
            break;
        }
        
        case 0x20://DIVIDE
        {
            if (value == 0) {
                sc_regSet(FLAG_DIVISION_BY_ZERO, 1);
                return -1;
            }
            accumulator /= value;
            break;
        }

        case 0x21://MUL
        {
            int result = accumulator * value;
            if (result > 0x7FFF || result < -0x7FFF) {
                sc_regSet(FLAG_OVERFLOW, 1);
                return -1;
            }
            accumulator = result & 0x7FFF;
            break;
        }
          
        // Логические операции   
        case 0x34: // AND
                {
                    int mem_value;
                    if (sc_memoryGet(operand, &mem_value) != 0) {
                        //sc_regSet(FLAG_MEMORY_ERROR, 1);
                        return -1;
                    }
                    
                    accumulator &= mem_value;
                    accumulator &= 0x7FFF; // Сохраняем только 15 бит
                    
                    sc_icounterAdd(1); // Переход к следующей команде
                    break;
                }
            
                case 0x35: // OR
                {
                    int mem_value;
                    if (sc_memoryGet(operand, &mem_value) != 0) {
                        //sc_regSet(FLAG_MEMORY_ERROR, 1);
                        return -1;
                    }
                    
                    accumulator |= mem_value;
                    accumulator &= 0x7FFF; // Сохраняем только 15 бит
                    
                    sc_icounterAdd(1); // Переход к следующей команде
                    break;
                }
            
        // Операции перехода
        case 0x28: // JUMP
            // Затем обрабатываем сам прыжок
            if (operand < 0 || operand >= MEMORY_SIZE) {
                //sc_regSet(FLAG_MEMORY_ERROR, 1);
                return -1;
            }
            sc_icounterSet(operand);
            selected = operand;
        return 0;
            
        case 0x29: // JNEG
                        if ((accumulator & 0x7FFF) != 0 && (accumulator & 0x4000)) {
                    // Если аккумулятор НЕ ноль И отрицательный -> переход
                    sc_icounterSet(operand);
                } else {
                    // Иначе -> пропускаем переход (инкрементируем счётчик)
                    sc_icounterAdd(1);
                }
            break;
            
            case 0x2A: // JZ
            {
                if ((accumulator & 0x7FFF) == 0) {
                    if (operand >= 0 && operand < MEMORY_SIZE) {
                        sc_icounterSet(operand);
                        selected = operand;
                        updateDisplay();
                    } else {
                        sc_regSet(FLAG_MEMORY_ERROR, 1);
                        return -1;
                    }
                } else {
                    sc_icounterAdd(1);
                }
                break;
            }  
            
        case 0x2B: // HALT
            running = 0;
            auto_run = 0;
            sc_regSet(FLAG_IGNORE_CLOCK, 1);
            sprintf(io_buffer, "HALT at %04X", selected);
            break;
            
        default:
            sc_regSet(FLAG_INVALID_COMMAND, 1);
            return -1;
    }
    return 0;
}

void CU() {
    if (!running) return;
    
    int ic;
    sc_icounterGet(&ic);
    int value;
    int sign, command, operand;
    
    if (sc_memoryGet(ic, &value) != 0) {
        sc_regSet(FLAG_MEMORY_ERROR, 1);
        return;
    }

    // Проверяем, достигли ли конца строки
    if ((ic + 1) % MEMORY_COLS == 0) {
        // Добавляем всю текущую строку в кэш
        int row = ic / MEMORY_COLS;
        for (int j = 0; j < MEMORY_COLS; j++) {
            int addr = row * MEMORY_COLS + j;
            update_cache(addr);
        }
    }
    
    // Выполняем команду
    if (sc_commandDecode(value, &sign, &command, &operand) == 0) {
        ALU(command, operand, ic);
    }

    // Для всех команд, кроме переходов, увеличиваем IC
    if (command != 0x28 && command != 0x29 && command != 0x2A && command != 0x2B) {
        sc_icounterAdd(1);
        
        // Проверяем, не перешли ли мы на новую строку после увеличения IC
        int new_ic;
        sc_icounterGet(&new_ic);
        if (new_ic % MEMORY_COLS == 0) {
            // Если перешли на новую строку, добавляем предыдущую строку в кэш
            int prev_row = (new_ic - 1) / MEMORY_COLS;
            for (int j = 0; j < MEMORY_COLS; j++) {
                int addr = prev_row * MEMORY_COLS + j;
                update_cache(addr);
            }
        }
    }

    // Всегда синхронизируем выделенную ячейку с IC
    sc_icounterGet(&selected);
    updateDisplay();
}




void IRC(int signum) {
    if (signum == SIGALRM && auto_run) {
        T++;
        
        int ic;
        sc_icounterGet(&ic);
        int row = ic / MEMORY_COLS;
        
        // Проверяем наличие строки в кэше
        int interval = cache.valid[row] ? 2 : 8;
        
        if (T >= interval) {
            CU();
            T = 0;
        }
        
        printCounters();
    } 
    else if (signum == SIGUSR1) {
        sc_memoryInit();
        sc_regInit();
        accumulator = 0;
        sc_icounterSet(0);
        selected = 0;
        auto_run = 0;
        running = 1;
        T = 0;
        memset(io_buffer, 0, sizeof(io_buffer));
        cache_init();
        updateDisplay();
    }
}

void startTimer() {
    signal(SIGALRM, IRC);  
    struct itimerval timer;
    timer.it_interval.tv_sec = 1;
    timer.it_interval.tv_usec = 0; // 0.2 секунды
    timer.it_value = timer.it_interval;
    setitimer(ITIMER_REAL, &timer, NULL);
    T = 0; 
}

void stopTimer() {
    struct itimerval timer = {0}; 
    setitimer(ITIMER_REAL, &timer, NULL);
    T = 0;
}

void handleInput() {
    enum keys key;
    if (rk_readkey(&key)) return;
    
    switch (key) {
        case ESC: 
            
            stopTimer();
            drawInterface();
            exit(0);
            running = 0;
            break;

        case LEFT:
            selected = (selected == 0) ? MEMORY_SIZE - 1 : selected - 1;
            sc_icounterSet(selected);
            break;
            
        case RIGHT:
            selected = (selected == MEMORY_SIZE - 1) ? 0 : selected + 1;
            sc_icounterSet(selected);
            break;
            
        case UP:
            selected = (selected < 10) ? MEMORY_SIZE - (10 - selected) : selected - 10;
            sc_icounterSet(selected);
            break;
            
        case DOWN:
            selected = (selected >= MEMORY_SIZE - 10) ? (selected % 10) : selected + 10;
            sc_icounterSet(selected);
            break;
            
        case ENTER:
            inPlaceInput(INPUTCELL);
            break;
            
        case A:
            //inPlaceInput(INPUTACCUM);
            mt_gotoXY(27, 2);
            printf(WHITE_TEXT BLACK_BG "ввод аккумулятора:          ");  // Поле для ввода
            mt_gotoXY(27, 21);  // Курсор в середину поля
            int new_value;
            if (rk_readvalue(&new_value, 10) == 0) {  // Ввод 4 hex-цифр
            accumulator = new_value & 0x7FFF;  // Обрезаем до 14 бит
            }
            mt_gotoXY(27, 2);
            printf("%*s", 50, " ");
            break;

        case Q:
            //inPlaceInput(INPUTICOUNTER);
            mt_gotoXY(27, 2);
            printf(WHITE_TEXT BLACK_BG "Ввод счетчика команд (0-127): ");
            mt_gotoXY(27, 30);  // Позиция для ввода значения
            
            rk_mytermregime(1, 1, 1, 1, 1);  // Включаем режим ввода
            mt_setcursorvisible(1);
            
            int ic_value;
            char input_buf[10];
            int bytes_read = read(STDIN_FILENO, input_buf, sizeof(input_buf)-1);
            
            if(bytes_read > 0) {
                input_buf[bytes_read] = '\0';
                ic_value = strtol(input_buf, NULL, 10);
                
                if(ic_value >= 0 && ic_value < MEMORY_SIZE) {
                    sc_icounterSet(ic_value);
                    selected = ic_value;  // Перемещаем выделение на новую ячейку
                } else {
                    sc_regSet(FLAG_MEMORY_ERROR, 1);
                }
            }
            
            rk_mytermregime(0, 1, 1, 0, 0);  // Возвращаем стандартный режим
            mt_setcursorvisible(0);
            break;
        case L:
            memoryLoad();
            cache_init();

            break;
            
        case S:
            memorySave();
            break;
            
            case I:
            sc_memoryInit();
            sc_regSet(FLAG_OVERFLOW, 0);
            sc_regSet(FLAG_DIVISION_BY_ZERO, 0);
            sc_regSet(FLAG_MEMORY_ERROR, 0);
            sc_regSet(FLAG_INVALID_COMMAND, 0);
            sc_regSet(FLAG_IGNORE_CLOCK, 1);
            accumulator = 0;
            sc_icounterSet(0);
            selected = 0;
            auto_run = 0;
            running = 1;
            cache_init();

        
            // Очищаем историю изменений (IN-OUT)
            for (int i = 0; i < 5; i++) {
                last_changed_addresses[i] = -1;
            }
            break;
        case R:
            auto_run = !auto_run;
            if (auto_run) {
                running = 1;
                sc_regSet(FLAG_IGNORE_CLOCK,0);
                startTimer();
            } else {
                sc_regSet(FLAG_IGNORE_CLOCK,1);
                stopTimer();
            }
            break;
            
        case t:
            if (!auto_run) {  // Убираем проверку interactive_mode, она не нужна
                running = 1;  // Устанавливаем running в 1, чтобы CU выполнил команду
                CU();
                running = 0;  // Сбрасываем running после выполнения
            }
            break;
            
        default:
            break;
    }
    updateDisplay();
}

void setCurrentCell(int addr) {
    if (addr < 0 || addr >= MEMORY_SIZE) return;
    selected = addr;
    sc_icounterSet(addr);
    updateDisplay();
}

void cache_init() {
    for (int i = 0; i < MEMORY_ROWS; i++) {
        cache.valid[i] = 0;
        for (int j = 0; j < MEMORY_COLS; j++) {
            cache.data[i][j] = 0;
        }
    }

    for (int i = 0; i < CACHE_HISTORY_SIZE; i++) {
        last_changed_rows[i] = -1;
    }
}

void update_cache(int address) {
    int row = address / MEMORY_COLS;
    
    // Обновляем всю строку в кэше
    for (int col = 0; col < MEMORY_COLS; col++) {
        int addr = row * MEMORY_COLS + col;
        int value;
        sc_memoryGet(addr, &value);
        cache.data[row][col] = value;
    }
    
    // Помечаем строку как валидную
    cache.valid[row] = 1;
    
    // Обновляем историю кэша только если это новая строка
    if (last_changed_rows[0] != row) {
        // Сдвигаем все записи
        for (int i = CACHE_HISTORY_SIZE - 1; i > 0; i--) {
            last_changed_rows[i] = last_changed_rows[i - 1];
        }
        last_changed_rows[0] = row;
    }
}

int isInCache(int address) {
    int row = address / MEMORY_COLS;
    // Проверяем, что вся строка в кэше
    return cache.valid[row] && (cache.data[row][0] != -1);
}


void printCache() {
    // Очистка
    for (int y = 20; y <= 25; y++) {
        mt_gotoXY(y, 1);
        printf("%-77s", "");
    }

    // Рамка
    bc_box(1, 19, 79, 26, WHITE, BLACK, "Кэш-память", GREEN, WHITE);

    // Выводим все валидные строки кэша
    int printed = 0;
    for (int row = 0; row < MEMORY_ROWS && printed < CACHE_HISTORY_SIZE; row++) {
        if (cache.valid[row]) {
            mt_gotoXY(20 + printed, 2);
            printf(" %2d0: ", row);

            for (int col = 0; col < MEMORY_COLS; col++) {
                int value = cache.data[row][col];
                int sign = (value >> 14) & 0x1;
                int opcode = (value >> 7) & 0x7F;
                int operand = value & 0x7F;

                printf("%c%02X%02X  ", sign ? '-' : '+', opcode, operand);
            }
            printed++;
        }
    }
}


int main() {
    sc_memoryInit();
    sc_regInit();
    sc_accumulatorInit();
    sc_icounterInit();
    loadFont();
    initMemory(MEMORY_MAX_SIZE);
    
    rk_mytermregime(0, 1, 1, 0, 0);
    mt_setcursorvisible(0);

    signal(SIGALRM, IRC);
    signal(SIGUSR1, IRC);
    cache_init();
    
    while (1) {
        drawInterface();
        updateDisplay();
        handleInput();
        usleep(10000);
    }
    
    rk_mytermregime(1, 1, 1, 1, 0);
    mt_setcursorvisible(1);
    mt_clrscr();
    return 0;
}
