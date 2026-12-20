#ifndef __MMA7660_H__
#define __MMA7660_H__
#include "types.h"

//mma7660fc
#define maddr 0x4c
#define xaxis 0x00
#define yaxis 0x01
#define zaxis 0x02
#define mode  0x07
#define sa    0x08
#define stand 0x00
#define act   0x01

//I2C
void i2c_init(void);
void i2c_start(void);
void i2c_restart(void);
void i2c_write(s8);
void i2c_writeb(s8, s8, s8);
s8 i2c_readb(s8, s8);
s8 i2c_nack(void);
s8 i2c_mack(void);
void i2c_stop(void);

//mma7660fc
void mmawrite(s8, s8);
s8 mmaread(s8);
void mma_init(void);
s8 getaxis(s8);

#endif
