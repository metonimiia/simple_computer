#ifndef BC_CHARS_H
#define BC_CHARS_H

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include<math.h>
#include "myTerm.h"  // Здесь уже объявлен enum colors

// Символы рамок для псевдографики
#define BOXCHAR_TL "l"
#define BOXCHAR_TR "k"
#define BOXCHAR_BL "m"
#define BOXCHAR_BR "j"
#define BOXCHAR_HOR "q"
#define BOXCHAR_VERT "x"
#define BYTE 8
#define SIZE 2
#define ARR_SIZE 2
enum Colors
{
  Fblack = 30,
  Fred,
  Fgreen,
  Fyellow,
  Fblue,
  Fmagenta,
  Fcyan,
  Fgray,
  Fdef = 39,

  Bblack = 40,
  Bred,
  Bgreen,
  Byellow,
  Bblue,
  Bmagenta,
  Bcyan,
  Bgray,
  Bdef = 49
};
// Функции
int bc_getbigcharpos (int big[ARR_SIZE], int x, int y, int *value);
int bc_bigcharread (int fd, int *big, int need_count, int *count);
int bc_bigcharwrite (int fd, int *big, int count);
bc_printbigchar (int bigchar[SIZE], int x, int y, enum colors fg,
    enum colors bg);
int bc_setbigcharpos (int big[ARR_SIZE], int x, int y, int value);
void
printBigCell (int address, int bigchars[18][ARR_SIZE]);

int bc_printA(char *str);
int bc_strlen(char *str);
int bc_box(int x1, int y1, int x2, int y2,
           enum colors box_fg, enum colors box_bg,
           char *header, enum colors header_fg, enum colors header_bg);

           


#endif // BC_CHARS_H
