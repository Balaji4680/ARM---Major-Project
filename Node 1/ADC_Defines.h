//ADC_defines.h

#define FOSC 12000000
#define CCLK (FOSC*5)
#define PCLK (CCLK/4)
#define ADCLK 3000000
#define CLKDIV_VALUE ((PCLK/ADCLK)-1)

//SFRs
//ADCR - A/D Control Register

#define CLKDIV 8
#define PDN_BIT 21
#define START_CONV 24

#define RESULT 6
#define DONE_BIT 31

