#ifndef EEPROM_H
#define EEPROM_H

unsigned char EEPROM_Write(
    unsigned int address,
    unsigned char data
);

unsigned char EEPROM_Read(
    unsigned int address,
    unsigned char *data
);

#endif

