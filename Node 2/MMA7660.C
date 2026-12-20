#include<lpc21xx.h>
#include "MMA7660.h"
#include "delay.h"
#include "types.h"

void i2c_init(void)
{
        PINSEL0&=~(0xF0);
        PINSEL0|=0x50;
        I2SCLL=((15000000/100000)/2);
        I2SCLH=((15000000/100000)/2);
        I2CONSET=1<<6;
}

void i2c_start(void)
{
        I2CONSET=1<<5;
        while(((I2CONSET>>3)&1)==0);
        I2CONCLR=1<<5;
}

void i2c_restart(void)
{
        I2CONSET=1<<5;
        I2CONCLR=1<<3;
        while(((I2CONSET>>3)&1)==0);
        I2CONCLR=1<<5;
}

void i2c_write(s8 data)
{
        I2DAT=data;
        I2CONCLR=1<<3;
        while(((I2CONSET>>3)&1)==0);
}

s8 i2c_nack(void)
{
        I2CONCLR=1<<2;
        I2CONCLR=1<<3;
        while(((I2CONSET>>3)&1)==0);
        return I2DAT;
}

s8 i2c_mack(void)
{
        I2CONSET=1<<2;
        I2CONCLR=1<<3;
        while(((I2CONSET>>3)&1)==0);
        I2CONCLR=1<<2;
        return I2DAT;
}

void i2c_stop(void)
{
        I2CONSET=1<<4;
        I2CONCLR=1<<3;
        while(I2CONSET&(1<<4));
}

void i2c_bit_write(s8 saddr,s8 reg,s8 data)
{
        i2c_start();
        i2c_write(saddr<<1);
        i2c_write(reg>>8);
        i2c_write(reg);
        i2c_write(data);
        i2c_stop();
        delay_ms(10);
}

s8 i2c_bit_read(s8 saddr,s8 reg)
{
        s8 data;
        i2c_start();
        i2c_write(saddr<<1);
        i2c_write(reg>>8);
        i2c_write(reg);
        i2c_restart();
        i2c_write((saddr<<1)|1);
        data=i2c_nack();
        i2c_stop();
        return data;
}


//mma7660fc

void mmawrite(s8 reg,s8 data)
{
        i2c_start();
        i2c_write((maddr<<1)&0xff);
        i2c_write(reg);
        i2c_write(data);
        i2c_stop();
}

s8 mmaread(s8 reg)
{
        s8 data;
        i2c_start();
        i2c_write((maddr<<1)&0xff);
        i2c_write(reg);
        i2c_restart();
        i2c_write((maddr<<1)|1);
        data=i2c_nack();
        i2c_stop();
        return data;
}

void mma_init(void)
{
        mmawrite(mode,stand);//standby(need to change stttings)
        mmawrite(sa,0x00); //120sample/s rate
        mmawrite(mode,act);
}

s8 getaxis(s8 reg)
{
        u8 data;
        data=mmaread(reg);

        do{
                IOSET0|=1<<21;
                data=mmaread(reg);
        }while((data&0x40));
        IOCLR0|=1<<21;
        data &=0x3f;
        if(data&0x20)
                data |=0xc0;
        return (s8)data;
}

