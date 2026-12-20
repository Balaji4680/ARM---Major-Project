#include<lpc21xx.h>
#include "types.h"
#include "delay.h"
#include "LCD.h"
#include "LCD_Defines.h"
//LCD

void WRITE_LCD_CMD(u8 cmd)
{
        //perform write operation(rw=0)
        SCLRBIT(IOCLR0,LCD_RW);
        //select command register(rs=0)
        SCLRBIT(IOCLR0,LCD_RS);
        //write cmd on to the data pins
        WRITEBYTE(IOPIN0,LCD_DATA,cmd);
        //apply H to L pulse on EN
        SSETBIT(IOSET0,LCD_EN);
        delay_us(1);
        SCLRBIT(IOCLR0,LCD_EN);
        //delay for all internal process
        delay_ms(2);
}

void Init_LCD(void){

        //cfg p0.4 t0 p0.7(lcd data pins) as output
        WRITEBYTE(IODIR0,LCD_DATA,0xFF);
        // cfg p0.15(rs),p0.10(rw) and p0.16(en) as output
        SETBIT(IODIR0,LCD_RS);
        SETBIT(IODIR0,LCD_RW);
        SETBIT(IODIR0,LCD_EN);

        delay_ms(15);
        WRITE_LCD_CMD(MODE_8BIT_1LINE);
        delay_ms(5);
        WRITE_LCD_CMD(MODE_8BIT_1LINE);
        delay_us(100);
        WRITE_LCD_CMD(MODE_8BIT_1LINE);

        WRITE_LCD_CMD(MODE_8BIT_2LINE);
        WRITE_LCD_CMD(DISP_ON_CUR_OFF);
        WRITE_LCD_CMD(0x10);
        WRITE_LCD_CMD(CLEAR_LCD);
        WRITE_LCD_CMD(SHIFT_CUR_RIGHT);

}

void WRITE_LCD_DATA(u8 ascii)
{
        SCLRBIT(IOCLR0,LCD_RW);
        //select data register(rs=1)
        SSETBIT(IOSET0,LCD_RS);
        //write data on to the data pins
        WRITEBYTE(IOPIN0,LCD_DATA,ascii);
        //apply H to L pulse on EN
        SSETBIT(IOSET0,LCD_EN); // EN = 1
        delay_us(1);
        SCLRBIT(IOCLR0,LCD_EN); // EN = 0
        //delay for internal process
        delay_ms(2);
}


void StrLCD(s8* str)
{
        while(*str)
        {
                WRITE_LCD_DATA(*str++);
        }
}

void u32LCD(u32 n)
{
        u8 a[10];
        s32 i=0;
        if(n==0)
        {
                WRITE_LCD_DATA('0');
        }
        while(n)
        {
                a[i++]=n%10+48;
                n/=10;
        }
        for(--i;i>=0;i--)
        {
                WRITE_LCD_DATA(a[i]);
        }
}
