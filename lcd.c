#include <LPC21xx.H>
#include "lcd.h"

#define RS (1<<8)
#define EN (1<<9)

void delay(unsigned int count)
{
    unsigned int i,j;

    for(i=0;i<count;i++)
        for(j=0;j<6000;j++);
}

void LCD_Pulse(void)
{
    IO0SET = EN;
    delay(1);

    IO0CLR = EN;
    delay(1);
}

void LCD_Nibble(unsigned char data)
{
    IO0CLR = 0xF0;
    IO0SET = (data & 0x0F) << 4;

    LCD_Pulse();
}

void LCD_Command(unsigned char cmd)
{
    IO0CLR = RS;

    LCD_Nibble(cmd >> 4);
    LCD_Nibble(cmd);

    delay(2);
}

void LCD_Data(unsigned char data)
{
    IO0SET = RS;

    LCD_Nibble(data >> 4);
    LCD_Nibble(data);

    delay(2);
}

void LCD_Init(void)
{
    PINSEL0 &= ~(0xFFF << 8);

    IO0DIR |= 0x3F0;

    delay(20);

    IO0CLR = RS | EN;

    LCD_Nibble(0x03);
    delay(5);

    LCD_Nibble(0x03);
    delay(2);

    LCD_Nibble(0x03);
    LCD_Nibble(0x02);

    LCD_Command(0x28);
    LCD_Command(0x0C);
    LCD_Command(0x06);
    LCD_Command(0x01);

    delay(2);
}

void LCD_String(char *str)
{
    while(*str)
    {
        LCD_Data(*str);
        str++;
    }
}

void LCD_Clear(void)
{
    LCD_Command(0x01);
    delay(2);
}

