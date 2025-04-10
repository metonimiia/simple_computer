#include "../include/bc_chars.h"


int
bc_printA(char *str)
{
    char buf[8];
    sprintf(buf, "\E(0%s\E(B", str);
    fputs(buf, stdout); // Выводим строку в стандартный вывод
    fflush(stdout);     // Принудительно очищаем буфер
    return 0;
}

int
bc_strlen (char *str)
{
  int count = 0;
  while (*str != '\0')
    {
      if ((*str) < 0x80 && *str >= 0)
        {
          count++;
          str++;
        }
      else if (((*str) & 0x7f) <= 0x5f && ((*str) & 0x7f) >= 0x40)
        {
          count++;
          str += 2;
        }
      else if (((*str) & 0x7f) <= 0x6f && ((*str) & 0x7f) >= 0x60)
        {
          count++;
          str += 3;
        }
      else if (((*str) & 0x7f) <= 0x77 && ((*str) & 0x7f) >= 0x70)
        {
          count++;
          str += 4;
        }
      else
        {
          return 0;
        }
    }

  return count;
}

int bc_box(int x1, int y1, int x2, int y2, enum colors box_fg, enum colors box_bg,
    char *header, enum colors header_fg, enum colors header_bg) {
int tmp;
int maxx, maxy;

int len_utf = bc_strlen(header);
int len_asc = strlen(header);

// Swap if necessary
if (x1 > x2) { tmp = x1; x1 = x2; x2 = tmp; }
if (y1 > y2) { tmp = y1; y1 = y2; y2 = tmp; }

mt_getscreensize(&maxy, &maxx);

if ((x1 < 0) || (y1 < 0) || (x2 > maxx) || (y2 > maxy) || (x2 - x1 < 2) || (y2 - y1 < 2))
 return -1;

mt_setbgcolor(box_bg);
mt_setfgcolor(box_fg);

// Top border
mt_gotoXY(y1, x1);
bc_printA(BOXCHAR_TL);
for (int i = x1 + 1; i < x2 - 1; i++)
 bc_printA(BOXCHAR_HOR);
bc_printA(BOXCHAR_TR);

// Vertical borders
for (int i = y1 + 1; i < y2 - 1; i++) {
 mt_gotoXY(i, x1);
 bc_printA(BOXCHAR_VERT);
 mt_gotoXY(i, x2 - 1);
 bc_printA(BOXCHAR_VERT);
}

// Bottom border
mt_gotoXY(y2 - 1, x1);
bc_printA(BOXCHAR_BL);
for (int i = x1 + 1; i < x2 - 1; i++)
 bc_printA(BOXCHAR_HOR);
bc_printA(BOXCHAR_BR);

// Header
mt_setfgcolor(header_fg);
mt_setbgcolor(header_bg);
int header_x;
if (len_asc == len_utf) {
 header_x = x1 + ((x2 - x1) - len_asc) / 2;
} else {
 header_x = x1 + ((x2 - x1) - len_utf) / 2;
}

if (header_x > x1 + 1) {
 mt_gotoXY(y1, header_x);
 write(STDOUT_FILENO, header, len_asc);
}

mt_setdefaultcolor();
return 0;
}
