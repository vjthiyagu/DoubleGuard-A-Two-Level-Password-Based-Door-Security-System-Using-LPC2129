#include <LPC21xx.h>

#include "eeprom.h"
#include "i2c.h"

#define EEPROM_BASE_ADDR  0x50

#define EEPROM_SIZE       1024


/* ---------------- EEPROM DEVICE ADDRESS ---------------- */

static unsigned char EEPROM_Device(unsigned int address)
{
    return EEPROM_BASE_ADDR |
           ((address >> 8) & 0x03);
}


/* ---------------- ACK POLLING ---------------- */

static unsigned char EEPROM_Wait_Ready(unsigned char device)
{
    unsigned int timeout;

    for(timeout = 0; timeout < 1000; timeout++)
    {
        if(!I2C_Start())
            continue;

        if(I2C_Write((device << 1) | 0))
        {
            I2C_Stop();

            return 1;
        }

        I2C_Stop();
    }

    return 0;
}


/* ---------------- EEPROM WRITE ---------------- */

unsigned char EEPROM_Write(
    unsigned int address,
    unsigned char data)
{
    unsigned char device;
    unsigned char memory;

    if(address >= EEPROM_SIZE)
        return 0;

    device = EEPROM_Device(address);

    memory = address & 0xFF;


    /* START */

    if(!I2C_Start())
        return 0;


    /* DEVICE ADDRESS + WRITE */

    if(!I2C_Write((device << 1) | 0))
    {
        I2C_Stop();
        return 0;
    }


    /* MEMORY ADDRESS */

    if(!I2C_Write(memory))
    {
        I2C_Stop();
        return 0;
    }


    /* DATA */

    if(!I2C_Write(data))
    {
        I2C_Stop();
        return 0;
    }


    /* STOP */

    I2C_Stop();


    /* Wait for internal EEPROM write cycle */

    if(!EEPROM_Wait_Ready(device))
        return 0;

    return 1;
}


/* ---------------- EEPROM READ ---------------- */

unsigned char EEPROM_Read(
    unsigned int address,
    unsigned char *data)
{
    unsigned char device;
    unsigned char memory;

    if(address >= EEPROM_SIZE)
    {
        *data = 0xFF;
        return 0;
    }

    device = EEPROM_Device(address);

    memory = address & 0xFF;


    /* START */

    if(!I2C_Start())
        return 0;


    /* DEVICE ADDRESS + WRITE */

    if(!I2C_Write((device << 1) | 0))
    {
        I2C_Stop();
        return 0;
    }


    /* MEMORY ADDRESS */

    if(!I2C_Write(memory))
    {
        I2C_Stop();
        return 0;
    }


    /* REPEATED START */

    if(!I2C_Start())
    {
        I2C_Stop();
        return 0;
    }


    /* DEVICE ADDRESS + READ */

    if(!I2C_Write((device << 1) | 1))
    {
        I2C_Stop();
        return 0;
    }


    /* READ DATA */

    if(!I2C_Read_NACK(data))
    {
        I2C_Stop();
        return 0;
    }


    /* STOP */

    I2C_Stop();

    return 1;
}

