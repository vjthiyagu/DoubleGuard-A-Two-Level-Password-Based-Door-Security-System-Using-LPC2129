
#include <LPC21xx.h>

#include "lcd.h"
#include "keypad.h"
#include "i2c.h"
#include "eeprom.h"
#include "gsm.h"

#define MASTER_FLAG_ADDR  0x1F
#define MASTER_PASS_ADDR  0x20
#define MASTER_FLAG       0xA5

#define GSM_NUMBER        "+919345854625"

#define BUZZER            (1 << 10)

/* Servo PWM5 on P0.21 */

#define SERVO_CLOSE       1000
#define SERVO_OPEN        2000

char master_password[5];
char entered_password[5];

char otp[5];

char otp_message[] = "DoubleGuard OTP: 0000.";

unsigned int random_seed = 12345;


/* FUNCTION DECLARATIONS */

void Delay(unsigned int count);
void Timer0_Init(void);

void Buzzer_Init(void);
void Buzzer_ON(void);
void Buzzer_OFF(void);
void Buzzer_Alert(void);

void Servo_Init(void);
void Servo_Unlock(void);
void Servo_Lock(void);

void ReadDigits(char *buffer, unsigned int length);

void Save_Master_Password(void);

unsigned char Verify_Master_Password(void);

void Generate_OTP(void);

unsigned char Verify_OTP(void);


/* ---------------- DELAY ---------------- */

void Delay(unsigned int count)
{
    unsigned int i, j;

    for(i = 0; i < count; i++)
    {
        for(j = 0; j < 1000; j++)
        {
            ;
        }
    }
}


/* ---------------- TIMER0 ---------------- */

void Timer0_Init(void)
{
    T0TCR = 0x02;

    T0PR = 14;

    T0MCR = 0x00;

    T0TCR = 0x01;
}


/* ---------------- BUZZER ---------------- */

void Buzzer_Init(void)
{
    IO0DIR |= BUZZER;

    IO0CLR = BUZZER;
}

void Buzzer_ON(void)
{
    IO0SET = BUZZER;
}

void Buzzer_OFF(void)
{
    IO0CLR = BUZZER;
}

void Buzzer_Alert(void)
{
    unsigned int i;

    for(i = 0; i < 3; i++)
    {
        Buzzer_ON();

        Delay(200);

        Buzzer_OFF();

        Delay(200);
    }
}


/* ---------------- SERVO ---------------- */

void Servo_Init(void)
{
    PINSEL1 &= ~(3 << 10);

    PINSEL1 |= (1 << 10);

    PWMTCR = 0x02;

    PWMPR = 14;

    PWMMR0 = 20000;

    PWMMR5 = SERVO_CLOSE;

    PWMMCR = (1 << 1);

    PWMPCR = (1 << 13);

    PWMLER = (1 << 0) | (1 << 5);

    PWMTCR = 0x09;
}

void Servo_Unlock(void)
{
    PWMMR5 = SERVO_OPEN;

    PWMLER = (1 << 5);
}

void Servo_Lock(void)
{
    PWMMR5 = SERVO_CLOSE;

    PWMLER = (1 << 5);
}


/* ---------------- PASSWORD INPUT ---------------- */

void ReadDigits(char *buffer, unsigned int length)
{
    unsigned int count = 0;

    char key;

    while(count < length)
    {
        key = KEYPAD_GetKey();

        if(key >= '0' && key <= '9')
        {
            buffer[count] = key;

            LCD_Data('*');

            count++;
        }
    }

    buffer[length] = '\0';
}


/* ---------------- PASSWORD STORAGE ---------------- */

void Save_Master_Password(void)
{
    unsigned int i;

    unsigned char matched;

    while(1)
    {
        LCD_Clear();

        LCD_String("SET MASTER PASS");

        LCD_Command(0xC0);

        ReadDigits(master_password, 4);


        LCD_Clear();

        LCD_String("CONFIRM PASS");

        LCD_Command(0xC0);

        ReadDigits(entered_password, 4);


        matched = 1;

        for(i = 0; i < 4; i++)
        {
            if(master_password[i] != entered_password[i])
            {
                matched = 0;

                break;
            }
        }

        if(matched)
            break;

        LCD_Clear();

        LCD_String("NOT MATCHED");

        Delay(1500);
    }


    for(i = 0; i < 4; i++)
    {
        EEPROM_Write(MASTER_PASS_ADDR + i,
                     master_password[i]);

        Delay(20);
    }


    EEPROM_Write(MASTER_FLAG_ADDR, MASTER_FLAG);

    Delay(100);


    LCD_Clear();

    LCD_String("PASS SAVED");

    Delay(1500);
}


/* ---------------- PASSWORD VERIFICATION ---------------- */

unsigned char Verify_Master_Password(void)
{
    unsigned int i;

    for(i = 0; i < 4; i++)
    {
        EEPROM_Read(MASTER_PASS_ADDR + i,
                    (unsigned char *)&master_password[i]);
    }


    LCD_Clear();

    LCD_String("ENTER MASTER");

    LCD_Command(0xC0);

    ReadDigits(entered_password, 4);


    for(i = 0; i < 4; i++)
    {
        if(master_password[i] != entered_password[i])
        {
            return 0;
        }
    }

    return 1;
}


/* ---------------- OTP GENERATION ---------------- */

void Generate_OTP(void)
{
    unsigned int x;

    unsigned int value;

    unsigned int i;


    /* Mix Timer0 counter into seed */

    random_seed ^= T0TC + 0x9E3779B9U;


    /* Xorshift32 */

    x = random_seed;

    if(x == 0)
        x = 12345;


    x ^= x << 13;

    x ^= x >> 17;

    x ^= x << 5;


    random_seed = x;


    /* Generate 0000 to 9999 */

    value = x % 10000;


    otp[0] = (value / 1000) + '0';

    otp[1] = ((value / 100) % 10) + '0';

    otp[2] = ((value / 10) % 10) + '0';

    otp[3] = (value % 10) + '0';

    otp[4] = '\0';


    /* Insert OTP into SMS */

    for(i = 0; i < 4; i++)
    {
        otp_message[17 + i] = otp[i];
    }
}


/* ---------------- OTP VERIFICATION ---------------- */

unsigned char Verify_OTP(void)
{
    char entered_otp[5];

    unsigned int attempt;

    unsigned int i;

    unsigned char matched;


    for(attempt = 0; attempt < 3; attempt++)
    {
        LCD_Clear();

        LCD_String("ENTER 4-DIGIT OTP");

        LCD_Command(0xC0);

        ReadDigits(entered_otp, 4);


        matched = 1;

        for(i = 0; i < 4; i++)
        {
            if(entered_otp[i] != otp[i])
            {
                matched = 0;

                break;
            }
        }


        if(matched)
        {
            return 1;
        }


        LCD_Clear();

        LCD_String("WRONG OTP");

        Buzzer_Alert();

        Delay(1000);
    }

    return 0;
}


/* ---------------- MAIN ---------------- */

int main(void)
{
    unsigned char flag;

    unsigned int attempt;


    /* INITIALIZATION */

    LCD_Init();

    KEYPAD_Init();

    I2C_Init();

    Buzzer_Init();

    Servo_Init();

    Timer0_Init();

    Servo_Lock();


    LCD_Clear();

    LCD_String("DOUBLE GUARD");

    LCD_Command(0xC0);

    LCD_String("SYSTEM START");

    Delay(2000);


    /* GSM INITIALIZATION */

    if(GSM_Init() == 0)
    {
        LCD_Clear();

        LCD_String("GSM INIT ERROR");

        while(1);
    }


    /* EEPROM PASSWORD CHECK */

    EEPROM_Read(MASTER_FLAG_ADDR, &flag);


    if(flag != MASTER_FLAG)
    {
        Save_Master_Password();
    }


    /* CONTINUOUS AUTHENTICATION */

    while(1)
    {
        Servo_Lock();


        /* STEP 1: MASTER PASSWORD */

        LCD_Clear();

        LCD_String("MASTER LOGIN");


        for(attempt = 0; attempt < 3; attempt++)
        {
            if(Verify_Master_Password())
            {
                break;
            }


            LCD_Clear();

            LCD_String("WRONG PASSWORD");

            Buzzer_Alert();

            Delay(1500);
        }


        if(attempt == 3)
        {
            LCD_Clear();

            LCD_String("TOO MANY TRIES");

            Servo_Lock();

            Buzzer_Alert();

            Delay(5000);

            continue;
        }


        /* STEP 2: MASTER ACCEPTED */

        LCD_Clear();

        LCD_String("MASTER ACCEPTED");

        Delay(1500);


        /* STEP 3: GENERATE OTP */

        Generate_OTP();


        /* STEP 4: SEND OTP */

        LCD_Clear();

        LCD_String("SENDING OTP");

        LCD_Command(0xC0);

        LCD_String("PLEASE WAIT");


        if(!GSM_SendSMS(GSM_NUMBER, otp_message))
        {
            LCD_Clear();

            LCD_String("OTP SEND ERROR");

            Buzzer_Alert();

            Delay(2000);

            continue;
        }


        LCD_Clear();

        LCD_String("OTP SENT");

        Delay(1500);


        /* STEP 5: VERIFY OTP */

        if(Verify_OTP())
        {
            LCD_Clear();

            LCD_String("ACCESS GRANTED");

            Delay(1000);


            /* STEP 6: UNLOCK SERVO */

            Servo_Unlock();

            LCD_Clear();

            LCD_String("DOOR UNLOCKED");

            Delay(5000);


            /* STEP 7: LOCK SERVO */

            Servo_Lock();

            LCD_Clear();

            LCD_String("DOOR LOCKED");

            Delay(2000);
        }
        else
        {
            Servo_Lock();

            LCD_Clear();

            LCD_String("ACCESS DENIED");

            Buzzer_Alert();

            Delay(2000);
        }


        /* STEP 8: RETURN TO LOGIN */

        Servo_Lock();

        LCD_Clear();

        LCD_String("SYSTEM LOCKED");

        Delay(1500);
    }
}
