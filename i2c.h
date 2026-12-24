#ifndef I2C_H
#define I2C_H

void I2C_Init(void);

unsigned char I2C_Start(void);

unsigned char I2C_Write(unsigned char data);

unsigned char I2C_Read_NACK(unsigned char *data);

void I2C_Stop(void);

#endif