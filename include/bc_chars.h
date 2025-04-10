#ifndef BC_CHARS_H
#define BC_CHARS_H

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include "myTerm.h"  // Здесь уже объявлен enum colors

// Символы рамок для псевдографики
#define BOXCHAR_TL "l"
#define BOXCHAR_TR "k"
#define BOXCHAR_BL "m"
#define BOXCHAR_BR "j"
#define BOXCHAR_HOR "q"
#define BOXCHAR_VERT "x"

// Функции
int bc_printA(char *str);
int bc_strlen(char *str);
int bc_box(int x1, int y1, int x2, int y2,
           enum colors box_fg, enum colors box_bg,
           char *header, enum colors header_fg, enum colors header_bg);

#endif // BC_CHARS_H
