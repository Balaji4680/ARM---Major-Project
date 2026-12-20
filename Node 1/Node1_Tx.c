#include <lpc21xx.h>
#include "CAN.h"
#include "ADC.h"
#include "CAN_Defines.h"
#include "delay.h"
#include "DS18B20.h"

#define FUEL_CH_NO 1
#define EMPTY_TANK 100
#define FULL_TANK  900

#define TEMP_THRESHOLD     800
#define FUEL_THRESHOLD     15

u32 cal_Fuel_Percentage(u32 measured)
{
    s32 num, den, p;

    num = (s32)measured - (s32)EMPTY_TANK;
    den = (s32)FULL_TANK - (s32)EMPTY_TANK;

    if(den == 0)
        return 0;

    p = (num * 100) / den;

    if(p < 0)
        p = 0;

    if(p > 100)
        p = 100;

    return (u32)p;
}

int main(void)
{
    CANF TxF;

    int temperature;
    u16 temp_data;

    u32 dval;
    f32 eAR;
    u32 fuel_percentage;

    u8 node_status_count = 0;

    Init_ADC1();
    Init_CAN1();
    DS18B20_Init();

    TxF.bitF.rtr = 0;

    while(1)
    {
        // Read fuel sensor

        Read_ADC1(FUEL_CH_NO, &dval, &eAR);

        fuel_percentage = cal_Fuel_Percentage(dval);

        // Read temperature sensor

        temperature = DS18B20_ReadTemp_x10();

        if(temperature == -9999 || temperature == -9998)
        {
            delay_ms(1000);
            continue;
        }

        temp_data = (u16)temperature;

        // --------------------------------
        // 1. Temperature and Fuel - ID 0x200
        // --------------------------------

        TxF.id = TEMP_and_FUEL;
        TxF.bitF.dlc = 3;

        TxF.data[0] = ((u32)(temp_data & 0xFF)) |
                      ((u32)((temp_data >> 8) & 0xFF) << 8) |
                      ((u32)(fuel_percentage & 0xFF) << 16);

        TxF.data[1] = 0;

        CAN1_Tx(TxF);

        // --------------------------------
        // 2. Engine Overheating - ID 0x100
        // --------------------------------

        TxF.id = ENGINE_OVER_HEAT;
        TxF.bitF.dlc = 1;

        if(temperature > TEMP_THRESHOLD)
            TxF.data[0] = 1;       // Overheating active
        else
            TxF.data[0] = 0;       // Overheating clear

        TxF.data[1] = 0;

        CAN1_Tx(TxF);

        // --------------------------------
        // 3. Low Fuel - ID 0x110
        // --------------------------------

        TxF.id = LOW_FUEL;
        TxF.bitF.dlc = 1;

        if(fuel_percentage < FUEL_THRESHOLD)
            TxF.data[0] = 1;       // Low fuel active
        else
            TxF.data[0] = 0;       // Low fuel clear

        TxF.data[1] = 0;

        CAN1_Tx(TxF);

        // --------------------------------
        // 4. Node 1 Status - ID 0x700
        // --------------------------------

        TxF.id = NODE1_STATUS;
        TxF.bitF.dlc = 2;

        TxF.data[0] = 0x01 | ((u32)node_status_count << 8);
        TxF.data[1] = 0;

        CAN1_Tx(TxF);

        node_status_count++;

                IOCLR0 = 1<<8;
        delay_us(24);
    }
}
