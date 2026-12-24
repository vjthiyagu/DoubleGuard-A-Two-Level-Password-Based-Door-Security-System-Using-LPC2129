#include <LPC21xx.h>
#include "gsm.h"

#define SMSC_NUMBER "+919597083628"

/* GSM error status */
unsigned char GSM_Error = 0;

/* Delay function */
static void Delay(unsigned int count)
{
    unsigned int i, j;

    for(i = 0; i < count; i++)
        for(j = 0; j < 6000; j++);
}

/* UART0 initialization - proven configuration */
static void UART_Init(void)
{
    PINSEL0 &= ~0x0F;
    PINSEL0 |= 0x05;

    U0LCR = 0x83;
    U0DLL = 8;
    U0DLM = 0;
    U0LCR = 0x03;

    U0FCR = 0x07;
}

/* Send one character */
static void UART_SendChar(unsigned char ch)
{
    while(!(U0LSR & 0x20));
    U0THR = ch;
}

/* Send string */
static void UART_SendString(char *str)
{
    while(*str)
        UART_SendChar(*str++);
}

/* Clear old UART data */
static void UART_Clear(void)
{
    while(U0LSR & 0x01)
        (void)U0RBR;
}

/* Receive and search for a complete response token */
static unsigned char Wait_Token(
    char *token,
    unsigned int timeout)
{
    unsigned int i;
    unsigned int matched = 0;
    unsigned char ch;

    for(i = 0; i < timeout; i++)
    {
        if(U0LSR & 0x01)
        {
            ch = U0RBR;

            if(ch == token[matched])
            {
                matched++;

                if(token[matched] == '\0')
                    return 1;
            }
            else
            {
                matched = (ch == token[0]) ? 1 : 0;
            }
        }

        Delay(1);
    }

    return 0;
}

/* Send AT command and wait for OK */
static unsigned char GSM_Command(char *cmd)
{
    UART_Clear();

    UART_SendString(cmd);
    UART_SendString("\r\n");

    return Wait_Token("OK", 15000);
}

/* Initialize GSM */
unsigned char GSM_Init(void)
{
    GSM_Error = 0;

    UART_Init();

    Delay(2000);

    /* Test modem */
    if(!GSM_Command("AT"))
    {
        GSM_Error = 1;
        return 0;
    }

    /* Disable command echo */
    if(!GSM_Command("ATE0"))
    {
        GSM_Error = 2;
        return 0;
    }

    /* Configure SMS service centre */
    if(!GSM_Command(
        "AT+CSCA=\"" SMSC_NUMBER "\",145"))
    {
        GSM_Error = 3;
        return 0;
    }

    /* Enable SMS text mode */
    if(!GSM_Command("AT+CMGF=1"))
    {
        GSM_Error = 4;
        return 0;
    }

    GSM_Error = 0;

    return 1;
}

/* Send SMS */
unsigned char GSM_SendSMS(char *number, char *message)
{
    GSM_Error = 0;

    UART_Clear();

    /* Request SMS recipient */
    UART_SendString("AT+CMGS=\"");
    UART_SendString(number);
    UART_SendString("\"\r\n");

    /* Wait for SMS prompt */
    if(!Wait_Token(">", 20000))
    {
        GSM_Error = 5;
        return 0;
    }

    Delay(300);

    /* Send message */
    UART_SendString(message);

    /* Send CTRL+Z */
    UART_SendChar(26);

    /* Wait for message reference */
    if(!Wait_Token("+CMGS:", 30000))
    {
        GSM_Error = 6;
        return 0;
    }

    /* Wait for final modem OK */
    if(!Wait_Token("OK", 15000))
    {
        GSM_Error = 7;
        return 0;
    }

    GSM_Error = 0;

    return 1;
}

