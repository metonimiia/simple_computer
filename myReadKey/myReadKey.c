#include "../include/myReadKey.h"
#include "../include/mySimpleComputer.h"
#include "../include/myTerm.h"


int rk_readvalue(int *value, int timeout)
{
    enum keys key;
    int sign = 0, command = 0, operand = 0;
    int temp = 0;

    rk_mytermsave();
    rk_mytermregime(0, timeout, 1, 1, 0);

    // 1. Ввод знака
    if (rk_readkey(&key) != 0 || (key != PLUS && key != MINUS)) {
        rk_mytermrestore();
        return -1;
    }
    sign = (key == MINUS) ? 1 : 0;

    // 2. Ввод 2 hex-цифр для command
    for (int i = 0; i < 2; ++i) {
        if (rk_readkey(&key) != 0) {
            rk_mytermrestore();
            return -1;
        }

        if (key >= NUM0 && key <= NUM9) {
            temp = key - NUM0;
        } else if (key >= A && key <= F) {
            temp = 10 + (key - A);
        } else {
            rk_mytermrestore();
            return -1;
        }

        command = (command << 4) | temp;
    }

    if (command > 0x7F) {
        rk_mytermrestore();
        return -1;
    }

    // 3. Ввод 2 hex-цифр для operand
    for (int i = 0; i < 2; ++i) {
        if (rk_readkey(&key) != 0) {
            rk_mytermrestore();
            return -1;
        }

        if (key >= NUM0 && key <= NUM9) {
            temp = key - NUM0;
        } else if (key >= A && key <= F) {
            temp = 10 + (key - A);
        } else {
            rk_mytermrestore();
            return -1;
        }

        operand = (operand << 4) | temp;
    }

    if (operand > 0x7F) {
        rk_mytermrestore();
        return -1;
    }

    // 4. Сборка значения
    *value = (sign << 14) | (command << 7) | operand;

    rk_mytermrestore();
    return 0;
}




int
rk_readkey (enum keys *key)
{
  char buf[7] = { 0 };
  int len = 0;
  int r = read (STDIN_FILENO, buf, 6);
  if (r == -1)
    {
      return -1;
    }

  len = strlen (buf);

  if (len == 1)
    {
      if (strncmp (buf, "a", 1) == 0)
        *key = A;
      else if (strncmp (buf, "b", 1) == 0)
        *key = B;
      else if (strncmp (buf, "c", 1) == 0)
        *key = C;
      else if (strncmp (buf, "d", 1) == 0)
        *key = D;
      else if (strncmp (buf, "e", 1) == 0)
        *key = e;
      else if (strncmp (buf, "f", 1) == 0)
        *key = F;
      else if (strncmp (buf, "l", 1) == 0)
        *key = L;
      else if (strncmp (buf, "s", 1) == 0)
        *key = S;
      else if (strncmp (buf, "r", 1) == 0)
        *key = R;
      else if (strncmp (buf, "t", 1) == 0)
        *key = t;
      else if (strncmp (buf, "i", 1) == 0)
        *key = I;
      else if (strncmp (buf, "v", 1) == 0)
        *key = V;
      else if (strncmp (buf, "p", 1) == 0)
        *key = p;
      else if (strncmp (buf, "q", 1) == 0)
        *key = Q;
      else if (strncmp (buf, "0", 1) == 0)
        *key = NUM0;
      else if (strncmp (buf, "1", 1) == 0)
        *key = NUM1;
      else if (strncmp (buf, "2", 1) == 0)
        *key = NUM2;
      else if (strncmp (buf, "3", 1) == 0)
        *key = NUM3;
      else if (strncmp (buf, "4", 1) == 0)
        *key = NUM4;
      else if (strncmp (buf, "5", 1) == 0)
        *key = NUM5;
      else if (strncmp (buf, "6", 1) == 0)
        *key = NUM6;
      else if (strncmp (buf, "7", 1) == 0)
        *key = NUM7;
      else if (strncmp (buf, "8", 1) == 0)
        *key = NUM8;
      else if (strncmp (buf, "9", 1) == 0)
        *key = NUM9;
      else if (strncmp (buf, "-", 1) == 0)
        *key = MINUS;
      else if (strncmp (buf, "+", 1) == 0)
        *key = PLUS;
      else if (strncmp (buf, "\E", 1) == 0)
        *key = ESC;
      else if (strncmp (buf, "\n", 1) == 0)
        *key = ENTER;
      else
        *key = UNKNOWN;
    }
  else if (len == 3)
    {
      if (strncmp (buf, "\E[A", 3) == 0)
        *key = UP;
      else if (strncmp (buf, "\E[B", 3) == 0)
        *key = DOWN;
      else if (strncmp (buf, "\E[C", 3) == 0)
        *key = RIGHT;
      else if (strncmp (buf, "\E[D", 3) == 0)
        *key = LEFT;
      else
        *key = UNKNOWN;
    }
  else if (len == 5)
    {
      if (strncmp (buf, "\E[15~", 5) == 0)
        *key = F5;
      else if (strncmp (buf, "\E[17~", 5) == 0)
        *key = F6;
      else
        *key = UNKNOWN;
    }
  else
    *key = UNKNOWN;

  return 0;
}

int
rk_mytermsave ()
{
  struct termios term;
  FILE *file = fopen ("term.bin", "wb");

  if (tcgetattr (STDIN_FILENO, &term) != 0 || file == NULL)
    {
      return -1;
    }

  fwrite (&term, sizeof (term), 1, file);
  fclose (file);

  return 0;
}

int
rk_mytermrestore ()
{
  struct termios term;
  FILE *file = fopen ("term.bin", "rb");

  if (file == NULL || fread (&term, sizeof (term), 1, file) <= 0)
    {
      return -1;
    }

  fclose (file);
  tcsetattr (STDIN_FILENO, TCSAFLUSH, &term);

  return 0;
}

int
rk_mytermregime (int regime, int vtime, int vmin, int echo, int sigint)
{
  struct termios term;

  if (tcgetattr (STDIN_FILENO, &term) != 0)
    {
      return -1;
    }

  if (regime == 0)
    {
      term.c_lflag &= ~ICANON;
      term.c_cc[VTIME] = vtime;
      term.c_cc[VMIN] = vmin;
    }
  else
    {
      term.c_lflag |= ICANON;
    }

  term.c_lflag = (echo == 0) ? term.c_lflag & ~ECHO : term.c_lflag | ECHO;

  term.c_lflag = (sigint == 0) ? term.c_lflag & ~ISIG : term.c_lflag | ISIG;

  tcsetattr (STDIN_FILENO, TCSANOW, &term);
  return 0;
}