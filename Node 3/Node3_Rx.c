#include<lpc21xx.h>
#include "CAN.h"
#include "CAN_Defines.h"
#include "LCD_Defines.h"
#include "delay.h"
#include "LCD.h"

#define TEMP_THRESHOLD_X10 800
#define FUEL_THRESHOLD     15

#define NODE1_0K                0X01 //change to whatever Node1 sends when healthy
#define NODE1_TIMEOUT_MS        3000 //about 3x Node1's transmit period

/* NODE2 : IDs and timing */
#define ID_ACCIDENT        0x080        /* byte0: 0=clear, 1=accident, 2=abnormal movement */
#define ID_ACCEL_DATA      0x210        /* bytes 0-2: X, Y, Z                              */
#define ID_NODE2_STATUS    0x701        /* byte0: status, byte1: rolling counter           */
#define NODE2_TIMEOUT_MS   3000         /* PDF: communication timeout = 3 s                */
#define DASH_REFRESH_MS    200          /* PDF: dashboard refresh = 200 ms                 */

int flag  = 0;
//LED's


/* NODE2 : 1 ms time base using Timer1 (PCLK = 15 MHz) */
void Init_Timer1(void)
{
        T1PR  = 14999;
        T1TCR = 1;
}

u32 Get_ms(void)
{
        return T1TC;
}

/* NODE2 : two parameters added at the end (accident, n2_fault) */
/* NODE1 : n1_fault added at the end */
void DisplayDashboard(s16 temp, u32 fuel,
                      u8 overheat, u8 low_fuel, u8 temp_valid,
                      u8 accident, u8 n2_fault, u8 n1_fault)
{
    WRITE_LCD_CMD(GOTO_LINE1_POS0);

    StrLCD("TEMP: ");
    if(temp_valid)
    {
        IOCLR0 = 1<<21;
    }

    if(temp < 0)
    {
        WRITE_LCD_DATA('-');
        u32LCD((u32)(-(s32)temp)/10);
    }
    else
    {
        u32LCD((u32)temp/10);
    }

    WRITE_LCD_DATA('.');
    WRITE_LCD_DATA(((temp < 0 ? -(s32)temp : temp) % 10) + '0');
    WRITE_LCD_DATA(0xDF);                  // degree symbol
    WRITE_LCD_DATA('C');
    StrLCD("    ");

    WRITE_LCD_CMD(GOTO_LINE2_POS0);

    /* NODE2 : Node 2 messages take line 2 first */
    if(accident == 1)
    {
        IOCLR0 = 1<<24;
        StrLCD("ACCIDENT ALERT");
        StrLCD("                ");
    }
    else if(n1_fault && n2_fault)
    {
        flag = 1;
        IOCLR1 = 1<<30;
        StrLCD("NODE 1&2 OFFLINE");
    }
    else if(n1_fault)                           /* NODE1 : added */
    {
        IOCLR1 = 1<<29;
        StrLCD("NODE 1 OFFLINE");
    }
    else if(n2_fault)
    {
        IOCLR1 = 1<<29;
        StrLCD("NODE 2 OFFLINE");
    }
    else if(accident == 2)
    {
        StrLCD("MOVEMENT WARNING");
        IOCLR1 = 1<<27;
        StrLCD("                  ");
    }
    else if(overheat && low_fuel)
    {
        StrLCD("HOT + LOW FUEL");
        IOCLR0 = 3<<22;
        IOSET0 = 1<<21;
        IOSET1 = 1<<28;
    }
    else if(overheat)
    {
        StrLCD("ENGINE OVERHEAT");
        IOCLR0 = 1<<22;
        IOSET0 = 1<<21;
    }
    else if(low_fuel)
    {
        StrLCD("LOW FUEL LEVEL");
        IOCLR0 = 1<<23;
        IOSET1 = 1<<28;
    }
    else
    {
        IOCLR1 = 1<<28;
        StrLCD("FUEL: ");
        u32LCD(fuel);
        WRITE_LCD_DATA('%');
        StrLCD("                  ");
    }
}

int main(void)
{
    CANF RxF;

    u16 temp_data;
    s16 temperature = 0;                /* NODE2 : initialised to 0 */

    u32 fuel_percentage = 0;            /* NODE2 : initialised to 0 */

    u8 overheat = 0,low_fuel = 0,temp_valid = 0;

    /* NODE2 : new variables */
    u8  accident = 0;                   /* 0 clear, 1 accident, 2 movement */
    u8  n2_fault = 0;
    u8  n1_fault = 0;                   /* NODE1 : added */
    u32 now, n1_last, n2_last, lastRefresh;     /* NODE1 : n1_last added */

    Init_CAN1();
    Init_LCD();
    Init_Timer1();                      /* NODE2 */
    IODIR0 |= (15<<21);
    IODIR1 |= 15<<27;

    IOSET0 = 15<<21;
    IOSET1 = 15<<27;

    WRITE_LCD_CMD(GOTO_LINE1_POS0);
    StrLCD("CAN RECEIVER");

    WRITE_LCD_CMD(GOTO_LINE2_POS0);
    StrLCD("WAITING...");

    delay_ms(1000);

    WRITE_LCD_CMD(0x01);

    now = Get_ms();                     /* NODE2 */
    n1_last = n2_last = lastRefresh = now;      /* NODE1 : n1_last added */

    while(1)
    {
        now = Get_ms();                 /* NODE2 */

        if(flag)
        {
            WRITE_LCD_CMD(GOTO_LINE2_POS0);
            StrLCD("                  ");
        }
        flag = 0;

        /* read ALL waiting frames, so the timeout can still run */
        while((C1GSR >> RBS_BIT) & 1)
        {
            CAN1_Rx(&RxF);

            /* use the data of the frame */
            switch(RxF.id)
            {
            // ----------------------------
            // Engine Overheating - 0x100
            // ----------------------------
            case ENGINE_OVER_HEAT:
                if(RxF.bitF.dlc >= 1)
                {
                    overheat = (u8)(RxF.data[0] & 0xFF);
                }
                break;

            // ----------------------------
            // Low Fuel - 0x110
            // ----------------------------
            case LOW_FUEL:
                if(RxF.bitF.dlc >= 1)
                {
                    low_fuel = (u8)(RxF.data[0] & 0xFF);
                }
                break;

            // ----------------------------
            // Temperature and Fuel - 0x200
            // ----------------------------
            case TEMP_and_FUEL:
                if(RxF.bitF.dlc >= 3)
                {
                    temp_data = (u16)(RxF.data[0] & 0xFF) |
                                (u16)(((RxF.data[0] >> 8) & 0xFF) << 8);

                    temperature = (s16)temp_data;

                    fuel_percentage = (RxF.data[0] >> 16) & 0xFF;

                    temp_valid = 1;
                }
                break;

            // ----------------------------  NODE2
            // Accident Warning - 0x080
            // ----------------------------
            case ID_ACCIDENT:
                if(RxF.bitF.dlc >= 1)
                {
                    accident = (u8)(RxF.data[0] & 0xFF);
                }
                break;
            }
        }

        /* NODE1 : 3 s timeout, old Node 1 data is not current any more */
        if(!n1_fault && ((now - n1_last) >= NODE1_TIMEOUT_MS))
        {
            n1_fault = 1;
            temp_valid = 0;
            overheat = 0;
            low_fuel = 0;
        }

        /* NODE2 : 3 s timeout, old Node 2 data is not current any more */
        if(!n2_fault && ((now - n2_last) >= NODE2_TIMEOUT_MS))
        {
            n2_fault = 1;
            accident = 0;
        }

        /* NODE2 : dashboard refresh every 200 ms */
        if((now - lastRefresh) >= DASH_REFRESH_MS)
        {
            lastRefresh = now;

            /* LEDs off just before redraw, so they stay on between refreshes */
            IOSET0 = 7<<22;
            IOSET1 = 1<<27;
            IOSET1 = 3<<29;

            if(temp_valid || accident || n1_fault || n2_fault)
            {
                DisplayDashboard(temperature, fuel_percentage,
                                 overheat, low_fuel, temp_valid,
                                 accident, n2_fault, n1_fault);
            }
        }
    }
}
