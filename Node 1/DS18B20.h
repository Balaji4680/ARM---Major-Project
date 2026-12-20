#ifndef __DS18B20_H__
#define __DS18B20_H__

void DS18B20_Init(void);
int DS18B20_Reset(void);
void DS18B20_WriteBit(unsigned char);
unsigned char DS18B20_ReadBit(void);
void DS18B20_WriteByte(unsigned char);
unsigned char DS18B20_ReadByte(void);
static unsigned char DS18B20_CRC(unsigned char *, unsigned char);
int DS18B20_ReadTemp_x10(void);


#endif
