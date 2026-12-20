#include <lpc21xx.h>
#include "DS18B20.h"
#include "CAN.h"
#include "delay.h"
#include "types.h"

#define DQ (1<<10)       // DS18B20 connected to P0.10

static void DS18B20_Release(void)
{
    IOCLR0 = DQ;
    IODIR0 &= ~DQ;
}

static void DS18B20_Low(void)
{
    IOCLR0 = DQ;
    IODIR0 |= DQ;
}

int DS18B20_Reset(void)
{
    int presence;

    DS18B20_Release();
    delay_us(5);

    DS18B20_Low();
    delay_us(480);

    DS18B20_Release();
    delay_us(70);

    presence = ((IOPIN0 & DQ) == 0);

    delay_us(410);

    return presence;
}

void DS18B20_WriteBit(u8 bit)
{
    DS18B20_Low();

    if(bit)
    {
        delay_us(6);
        DS18B20_Release();
        delay_us(64);
    }
    else
    {
        delay_us(60);
        DS18B20_Release();
        delay_us(10);
    }
}

u8 DS18B20_ReadBit(void)
{
    u8 bit;

    DS18B20_Low();
    delay_us(1);

    DS18B20_Release();
    delay_us(3);

    bit = ((IOPIN0 & DQ) != 0);

    delay_us(53);

    return bit;
}

void DS18B20_WriteByte(u8 data)
{
    u8 i;

    for(i=0; i<8; i++)
    {
        DS18B20_WriteBit(data & 1);
        data >>= 1;
    }
}

u8 DS18B20_ReadByte(void)
{
    u8 i, data=0;

    for(i=0; i<8; i++)
    {
        if(DS18B20_ReadBit())
            data |= (1<<i);
    }

    return data;
}

static u8 DS18B20_CRC(u8 *data, u8 length)
{
    u8 crc=0, i, j;

    for(i=0; i<length; i++)
    {
        crc ^= data[i];

        for(j=0; j<8; j++)
        {
            if(crc & 1)
                crc = (crc>>1) ^ 0x8C;
            else
                crc >>= 1;
        }
    }

    return crc;
}

void DS18B20_Init(void)
{
    PINSEL0 &= ~(3<<20);   // P0.10 as GPIO
    DS18B20_Release();

    // Configure DS18B20 for 10-bit resolution

    if(DS18B20_Reset())
    {
        DS18B20_WriteByte(0xCC);  // Skip ROM
        DS18B20_WriteByte(0x4E);  // Write Scratchpad

        DS18B20_WriteByte(75);    // TH register
        DS18B20_WriteByte(70);    // TL register
        DS18B20_WriteByte(0x3F);  // 10-bit resolution
    }
}

int DS18B20_ReadTemp_x10(void)
{
    u8 scratchpad[9];
    u8 i;
    s16 signed_raw;

    // Start temperature conversion

    if(DS18B20_Reset() == 0)
        return -9999;

    DS18B20_WriteByte(0xCC);  // Skip ROM
    DS18B20_WriteByte(0x44);  // Convert Temperature

    delay_ms(200);            // 10-bit conversion time

    // Read scratchpad

    if(DS18B20_Reset() == 0)
        return -9999;

    DS18B20_WriteByte(0xCC);  // Skip ROM
    DS18B20_WriteByte(0xBE);  // Read Scratchpad

    for(i=0; i<9; i++)
        scratchpad[i] = DS18B20_ReadByte();

    // Verify CRC

    if(DS18B20_CRC(scratchpad,8) != scratchpad[8])
        return -9998;

    // Combine temperature bytes (LSB first)

    signed_raw = (s16)((u16)scratchpad[0] |
                       ((u16)scratchpad[1]<<8));

    // Convert temperature into Celsius x10

    return ((s32)signed_raw * 10) / 16;
}
