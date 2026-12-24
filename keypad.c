#include <LPC21xx.h>
#include "keypad.h"

#define ROW_MASK 0x000F0000
#define COL_MASK 0x00F00000

const char keymap[4][4] =
{
    {'1','2','3','A'},
    {'4','5','6','B'},
    {'7','8','9','C'},
    {'*','0','#','D'}
};

void delay_key(unsigned int count)
{
    unsigned int i, j;

    for(i = 0; i < count; i++)
        for(j = 0; j < 6000; j++);
}

void KEYPAD_Init(void)
{
    IODIR1 |= ROW_MASK;
    IODIR1 &= ~COL_MASK;

    IO1SET = ROW_MASK;
}

char KEYPAD_GetKey(void)
{
    unsigned int row, col;
    unsigned int value;

    for(row = 0; row < 4; row++)
    {
        IO1SET = ROW_MASK;
        IO1CLR = (1U << (16 + row));

        delay_key(2);

        value = (IO1PIN & COL_MASK) >> 20;

        for(col = 0; col < 4; col++)
        {
            if(!(value & (1U << col)))
            {
                /* Debounce press */
                delay_key(3);

                value = (IO1PIN & COL_MASK) >> 20;

                if(!(value & (1U << col)))
                {
                    /* Wait until key is released */
                    while(!(IO1PIN & (1U << (20 + col))))
                    {
                        delay_key(1);
                    }

                    /* Debounce release */
                    delay_key(3);

                    IO1SET = ROW_MASK;

                    return keymap[row][col];
                }
            }
        }
    }

    IO1SET = ROW_MASK;

    return 0;
}

