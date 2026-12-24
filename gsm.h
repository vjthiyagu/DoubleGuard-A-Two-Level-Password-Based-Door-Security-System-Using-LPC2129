#ifndef GSM_H
#define GSM_H

extern unsigned char GSM_Error;

unsigned char GSM_Init(void);

unsigned char GSM_SendSMS(char *number, char *message);

#endif

