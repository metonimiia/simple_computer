#include "mySimpleComputer.h"
int
sc_commandEncode (int sign, int command, int operand, int *value)
{
  if (value == NULL || sign < 0 || sign > 1 || command < 0
      || command > 0x7F || operand < 0 || operand > 0x7F)
    {
      return -1;
    }

  *value = (sign << 14) | (command << 7) | operand;
  return 0;
}

int sc_commandDecode (int value, int *sign, int *command, int *operand)
{
    if (sign == NULL || command == NULL || operand == NULL)
        return -1;

    // Используем только 15 бит
    value = value & 0x7FFF;

    *sign = (value >> 14) & 0x1;       // Бит 14
    *command = (value >> 7) & 0x7F;    // Биты 7–13 (7 бит)
    *operand = value & 0x7F;           // Биты 0–6 (7 бит)

    return 0;
}



int
sc_commandValidate (int command)
{
  if (command < 0 || command > COMMAND_MASK)
    {
      return -1;
    }
  return 0;
}
