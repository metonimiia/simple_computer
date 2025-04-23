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

int selected = 0;
int running = 1;
int interactive_mode = 1;
extern int bigchars[18][2];
int memory[MEMORY_SIZE];
int accumulator = 0;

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
    }

}

void printCounters() {
    bc_box(73, 7, 100, 4, WHITE, BLACK, "Счетчик команд", RED, BLACK);
    mt_gotoXY(5, 74);

    int ic;
    sc_icounterGet(&ic);

    printf(WHITE_TEXT BLACK_BG);
    printf("T:00          IC:%04X\n", selected);  // Изменено memory[selected] & 0x7FFF на selected
    mt_setdefaultcolor();
}

void drawInterface() {
    mt_clrscr();
     bc_box(1, 19, 78, 26, WHITE, BLACK, "Кэш-память", GREEN, WHITE);
     bc_box(90, 19, 128, 26, WHITE, BLACK, "Клавиши", GREEN, WHITE);
    
    // Подсказки по клавишам
    mt_gotoXY(20, 95);
    printf("l - load  s - save i - reset");
    mt_gotoXY(21, 95);
    printf("r - run  t - step");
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
            // Успешное декодирование
            snprintf(buf, sizeof(buf), "%c%02X%02X", sign ? '-' : '+', command, operand);
        } else {
            // Невалидная команда
            snprintf(buf, sizeof(buf), " ????");
        }

        // Цвет выделения выбранной ячейки
        if (i == selected) {
            mt_setfgcolor(RED);
            mt_setbgcolor(WHITE);
        } else {
            mt_setfgcolor(WHITE);
            mt_setbgcolor(BLACK);
        }

        printf("%s  ", buf);
        mt_setdefaultcolor();

        // Переход на следующую строку каждые 10 ячеек
        if ((i + 1) % 10 == 0 && i != 0) {
            int row = 2 + (i + 1) / 10;
            mt_gotoXY(row, 2);
        }
    }

    mt_setdefaultcolor();
    printf("\n");
}

void printEditableCell() {
    bc_box(1, 16, 73, 19, WHITE, BLACK, "Редактируемая ячейка (формат)", RED, WHITE);
    mt_gotoXY(17, 2);

    uint16_t raw_value = memory[selected] & 0x7FFF;
    int is_negative = memory[selected] & 0x4000;

    int decimal_value;
    if (is_negative) {
        decimal_value = -((~raw_value & 0x3FFF) + 1);
    } else {
        decimal_value = raw_value;
    }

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

// Функция для отображения панели "Команда"
void printCommandPanel() {
    bc_box(100, 7, 128, 4, WHITE, BLACK, "Команда", RED, BLACK);
    mt_gotoXY(5, 104);

    int value;
    sc_memoryGet(selected, &value);

    int sign, command, operand;
    if (sc_commandDecode(value, &sign, &command, &operand) == 0) {
        if (is_valid_command(command)) {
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
    mt_gotoXY(30, 1);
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



void printDecodedCommand(int value) {
    int sign, command, operand;
    sc_commandDecode(value, &sign, &command, &operand);
    
    printf("Decoded command:\n");
    printf("Sign: %s\n", sign ? "-" : "+");
    printf("Command: %d (0x%X)\n", command, command);
    printf("Operand: %d (0x%X)\n", operand, operand);
}

void in_out(int addresses[5]) {
    // Рисуем рамку для блока IN--OUT
    bc_box(78, 19, 90, 26, WHITE, BLACK, "IN--OUT", GREEN, WHITE);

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

void printBigCell(int bigchars[18][ARR_SIZE]) {
    int value = 0;
    int sign = 0;
    int command = 0;
    int operand = 0;
    int address = selected;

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
    write(1, "\033[K", 3); // Очистка до конца строки
    sprintf(buf, "\033[0;%dmНомер редактируемой ячейки: %d", Fblue, address);
    write(1, buf, strlen(buf));
    
}

void inPlaceInput(int type) {
    int value = 0;
    int row, col;
    
    // Определяем позицию ввода в зависимости от типа
    if (type == INPUTCELL) {
        row = 2 + selected / 10;
        col = 2 + (selected % 10) * 7;
        sc_memoryGet(selected, &value);
    } 
    else if (type == INPUTACCUM) {
        row = 2;
        col = 78;
        sc_accumulatorGet(&value);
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
        return;
    }
    
    if (type == INPUTCELL) {
        sc_memorySet(selected, value);
    } 
    else if (type == INPUTACCUM) {
        sc_accumulatorSet(value);
    } 
    else if (type == INPUTICOUNTER) {
        sc_icounterSet(value);
    }
    
    mt_setcursorvisible(0);
}

void memorySave() {
    char filename[128] = {0};
    
    mt_gotoXY(27, 3);
    printf("Введите имя файла для сохранения: ");
    
    mt_setcursorvisible(1);
    rk_mytermsave();
    rk_mytermregime(1, 1, 1, 1, 0);
    
    read(STDIN_FILENO, filename, 127);
    filename[strcspn(filename, "\n")] = '\0'; // Убираем \n

    sc_memorySave(filename); // Сохраняем память

    // Добавляем сохранение аккумулятора в тот же файл
    FILE *file = fopen(filename, "ab"); // Открываем в режиме добавления
    if (file) {
        fwrite(&accumulator, sizeof(accumulator), 1, file);
        fclose(file);
    } else {
        sc_regSet(FLAG_MEMORY_ERROR, 1); // Если не удалось открыть
    }

    rk_mytermrestore();
    mt_setcursorvisible(0);
    mt_gotoXY(1, 26);
    printf("                                        ");
    mt_gotoXY(27, 3);
    printf("%*s", 50, " ");
}



void memoryLoad() {
    char filename[128] = {0};
    
    mt_gotoXY(29, 3);
    printf("Введите имя файла для загрузки: ");

    mt_setcursorvisible(1);
    rk_mytermsave();
    rk_mytermregime(1, 1, 1, 1, 0);

    read(STDIN_FILENO, filename, 127);
    filename[strcspn(filename, "\n")] = '\0';

    sc_memoryLoad(filename);  // Загружаем память

    // Загружаем аккумулятор из конца файла
    FILE *file = fopen(filename, "rb");
    if (file) {
        // Переходим к последним 2 байтам
        if (fseek(file, -sizeof(accumulator), SEEK_END) == 0) {
            fread(&accumulator, sizeof(accumulator), 1, file);
        }
        fclose(file);
    } else {
        sc_regSet(FLAG_MEMORY_ERROR, 1); // Ошибка чтения
    }

    rk_mytermrestore();
    mt_setcursorvisible(0);
    mt_gotoXY(1, 26);
    printf("                                        ");
    mt_gotoXY(29, 3);
    printf("%*s", 50, " ");
}



void updateDisplay() {
    printMemoryHex();
    printEditableCell();
    printAccumulator();
    printCounters();
    printFlags();
    printCommandPanel();
    printBigCell(bigchars);
    
    
    int addresses[5] = {0x00, 0x020, 0x039, 0x040, 0x057};
    in_out(addresses);
}

void handleInput() {
    enum keys key;
    if (rk_readkey(&key)) return;
    
    switch (key) {
        case ESC: 
            // Завершаем программу при нажатии ESC
            running = 0;  // Останавливаем выполнение
            stopTimer();  // Останавливаем таймер, если используется
            drawInterface();  // Обновляем интерфейс
            printf("\nЗавершение работы...\n");
            exit(0);  // Завершаем программу
            break;

            case LEFT:
            if (selected % 10 == 0)
                selected += (selected / 10 == 12) ? 7 : 9; // строка 12 — 8 ячеек, остальные — 10
            else
                selected--;
            break;
    
        case RIGHT:
            if ((selected / 10 == 12 && selected % 10 == 7) || 
                (selected / 10 < 12 && selected % 10 == 9))
            {
                selected -= (selected / 10 == 12) ? 7 : 9;
            } else {
                selected++;
            }
            break;
    
        case UP:
            if (selected < 10) {
                // из первой строки вверх — на последнюю строку (только 8 ячеек)
                int pos = selected % 10;
                if (pos < 8)
                    selected = 120 + pos;
                else
                    selected = 127; // на максимум допустимого
            } else {
                selected -= 10;
            }
            break;
    
        case DOWN:
            if (selected >= 120) {
                // в последней строке — вверх
                selected %= 10;
            } else if (selected + 10 < 128) {
                int next = selected + 10;
                // если попадем в строку 12, проверим, влезаем ли в 8 ячеек
                if (next >= 120 && next % 10 >= 8)
                    selected = 127;
                else
                    selected = next;
            }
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
             // Ввод счетчика команд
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
            break;
        case R:
            if (interactive_mode) {
                running = 1;
                interactive_mode = 0;
                startTimer(); // запускаем таймер: модель начнёт исполняться сама
            }
            break;
        case t:
            if (interactive_mode) {
                CU();             // Один шаг
                drawInterface();  // Обновляем интерфейс
            }
            break;                
        default:
            break;
    }
}

void CU() {
    int value, sign, command, operand;

    int ic;
    sc_icounterGet(&ic);
    printf("CU: IC=%d\n", ic);

    if (sc_memoryGet(ic, &value) != 0) {
        sc_regSet(FLAG_MEMORY_ERROR, 1);
        return;
    }

    printf("Read value = %04X from memory[%d]\n", value, ic);

    if (sc_commandDecode(value, &sign, &command, &operand) != 0) {
        sc_regSet(FLAG_INVALID_COMMAND, 1);
        sc_icounterAdd(1);
        return;
    }

    printf("Decoded command = %02X, operand = %02X\n", command, operand);

    if (ALU(command, operand) == -1) {
        sc_regSet(FLAG_INVALID_COMMAND, 1);
    }

    int next_ic;
    sc_icounterGet(&next_ic);
    int addresses[5] = { next_ic, -1, -1, -1, -1 };
    in_out(addresses);

    drawInterface();
}



int ALU(int command, int operand) {
    if (operand < 0 || operand >= MEMORY_SIZE) {
        sc_regSet(FLAG_MEMORY_ERROR, 1);
        return -1;
    }

    int value, ic;
    switch (command) {
        case 0x28: // JUMP
            sc_icounterSet(operand);
            break;

        case 0x29: // JNEG
            if (accumulator < 0)
                sc_icounterSet(operand);
            else
                sc_icounterAdd(1);
            break;

        case 0x2A: // JZ
            if (accumulator == 0)
                sc_icounterSet(operand);
            else
                sc_icounterAdd(1);
            break;

        case 0x2B: // HALT
            running = 0;
            interactive_mode = 1;
            stopTimer();
            break;

        case 0x34: // AND
            if (sc_memoryGet(operand, &value) != 0) {
                sc_regSet(FLAG_MEMORY_ERROR, 1);
                return -1;
            }
            accumulator &= value;
            sc_icounterAdd(1);
            break;

        case 0x35: // OR
            if (sc_memoryGet(operand, &value) != 0) {
                sc_regSet(FLAG_MEMORY_ERROR, 1);
                return -1;
            }
            accumulator |= value;
            sc_icounterAdd(1);
            break;

        default:
            sc_regSet(FLAG_INVALID_COMMAND, 1);
            return -1;
    }

    return 0;
}


void IRC(int signum) {
    if (signum == SIGALRM && running) {
        int ic;
        sc_icounterGet(&ic);

        if (ic < 0 || ic >= MEMORY_SIZE) {
            sc_regSet(FLAG_MEMORY_ERROR, 1);
            running = 0;
            interactive_mode = 1;
            stopTimer();
            return;
        }

        CU();                // Выполняем шаг (внутри уже всё работает через sc_icounter)
        drawInterface();     // Отображаем обновлённое состояние
    } else if (signum == SIGUSR1) {
        accumulator = 0;
        sc_icounterSet(0);         // <-- корректный способ обнулить instruction_counter
        sc_memoryInit();
        sc_regInit();
        running = 0;
        interactive_mode = 1;
        stopTimer();
        drawInterface();
    }
}



void startTimer() {
    signal(SIGALRM, IRC);  

    struct itimerval timer;
    timer.it_interval.tv_sec = 0;
    timer.it_interval.tv_usec = 500000; 
    timer.it_value = timer.it_interval;

    setitimer(ITIMER_REAL, &timer, NULL); 
}

void stopTimer() {
    struct itimerval timer = {0}; 
    setitimer(ITIMER_REAL, &timer, NULL);
}


int main() {
    sc_memoryInit();
    sc_regInit();
    sc_accumulatorInit();
    sc_icounterInit();
    loadFont();
    initMemory(MEMORY_MAX_SIZE);
    drawInterface();

    rk_mytermregime(0, 1, 1, 0, 0);
    mt_setcursorvisible(0);


    sc_regSet(FLAG_IGNORE_CLOCK, 1);
    sc_regSet(FLAG_INVALID_COMMAND, 1);

    interactive_mode = 1;
    running = 0;
    signal(SIGALRM, IRC);
    signal(SIGUSR1, IRC);
    while (1) {
        if (interactive_mode) {
            updateDisplay();
            handleInput();
            usleep(10000);
        } else {
            pause(); // Ждем сигнала
        }
    }
    

    rk_mytermregime(1, 1, 1, 1, 0);
    mt_setcursorvisible(1);
    mt_clrscr();

    return 0;
}

