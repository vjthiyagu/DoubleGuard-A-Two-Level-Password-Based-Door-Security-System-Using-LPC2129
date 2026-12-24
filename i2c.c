#include <LPC21xx.h>
#include "i2c.h"

#define I2C_AA       (1 << 2)
#define I2C_SI       (1 << 3)
#define I2C_STO      (1 << 4)
#define I2C_STA      (1 << 5)
#define I2C_EN       (1 << 6)

#define I2C_TIMEOUT  1000000

static unsigned char I2C_Wait(void)
{
    unsigned int timeout = I2C_TIMEOUT;

    while(!(I2CONSET & I2C_SI))
    {
        if(--timeout == 0)
            return 0;
    }

    return 1;
}


/* ---------------- I2C INITIALIZATION ---------------- */

void I2C_Init(void)
{
    /* P0.2 = SCL0, P0.3 = SDA0 */

    PINSEL0 &= ~(0xF0);
    PINSEL0 |= 0x50;

    /*
       Assuming PCLK = 15 MHz.
       SCL = 15 MHz / (75 + 75)
          = 100 kHz
    */

    I2SCLH = 75;
    I2SCLL = 75;

    I2CONCLR = I2C_AA | I2C_SI | I2C_STA;

    I2CONSET = I2C_EN;
}


/* ---------------- START ---------------- */

unsigned char I2C_Start(void)
{
    I2CONSET = I2C_STA;

    I2CONCLR = I2C_SI;

    if(!I2C_Wait())
        return 0;

    if(I2STAT != 0x08 && I2STAT != 0x10)
        return 0;

    I2CONCLR = I2C_STA;

    return 1;
}


/* ---------------- WRITE ---------------- */

unsigned char I2C_Write(unsigned char data)
{
    I2DAT = data;

    I2CONCLR = I2C_SI;

    if(!I2C_Wait())
        return 0;

    /*
       0x18 = SLA+W ACK
       0x28 = DATA ACK
       0x40 = SLA+R ACK
    */

    if(I2STAT == 0x18 ||
       I2STAT == 0x28 ||
       I2STAT == 0x40)
    {
        return 1;
    }

    return 0;
}


/* ---------------- READ ONE BYTE ---------------- */

unsigned char I2C_Read_NACK(unsigned char *data)
{
    /* Disable ACK for final byte */

    I2CONCLR = I2C_AA;

    I2CONCLR = I2C_SI;

    if(!I2C_Wait())
        return 0;

    /* Expected status = 0x58 */

    if(I2STAT != 0x58)
        return 0;

    *data = I2DAT;

    return 1;
}


/* ---------------- STOP ---------------- */

void I2C_Stop(void)
{
    unsigned int timeout = I2C_TIMEOUT;

    I2CONSET = I2C_STO;

    I2CONCLR = I2C_SI;

    while(I2CONSET & I2C_STO)
    {
        if(--timeout == 0)
            break;
    }
}

