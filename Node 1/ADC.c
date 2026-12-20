#include<lpc21xx.h>
#include "types.h"
#include "ADC.h"
#include "ADC_Defines.h"
#include "delay.h"
//ADC

void Init_ADC1()
{
        //make p1.27 to p1.30 as GPIO
        PINSEL1 = (PINSEL1 & ~(0xff << ((27-16)*2)));
        PINSEL1 |= 0x15400000;
        ADCR = 1 << PDN_BIT | CLKDIV_VALUE << CLKDIV;
}

void Read_ADC1(u32 chno, u32* dval, f32* eAR)
{
        //clear previous channel values
        ADCR &=~(255<<0);

        //select channel and start conversion
        ADCR |= 1<<chno|1<<START_CONV;

        //wait for 3usec
        delay_us(3);
        //check the done bit status
        while(((ADDR >> DONE_BIT)&1)==0);
        ADCR &= ~(1<<START_CONV);

        //extract 10bit digital output
        *dval = ((ADDR>>RESULT)&1023);

        //find eAR value
        *eAR = ((3.3/1023)*(*dval));
}
