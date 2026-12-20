#ifndef __LCD_DEFINES_H__
#define __LCD_DEFINES_H__
//Defines

#define SETBIT(WORD, BITPOS)  (WORD|=1<<BITPOS)
#define SSETBIT(WORD, BITPOS) (WORD=1<<BITPOS)
#define CLRBIT(WORD, BITPOS)  (WORD&=~(1<<BITPOS))
#define SCLRBIT(WORD ,BITPOS) (WORD=1<<BITPOS)
#define CPLBIT(WORD, BITPOS)  (WORD^=1<<BITPOS)
#define READBIT(WORD, BITPOS) ((WORD>>BITPOS)&1)

#define WRITEBYTE(WORD,SBITPOS,BYTE)\
                                (WORD=(WORD&~(255<<SBITPOS))|(BYTE<<SBITPOS))

#define WRITENIBBLE(WORD,SBITPOS,NIBBLE)\
                                (WORD=(WORD&~(15<<SBITPOS))|(NIBBLE<<SBITPOS))

#define WRITEBIT(WORD,SBITPOS,BIT)\
                                (WORD=(WORD&~(1<<SBITPOS))|(BIT<<SBITPOS))\

#define READBIT2(WORD, SBITPOS)     ((WORD >> BITPOS)&1)
#define READNIBBLE(WORD, SBITPOS)  ((WORD >> BITPOS)&15)
#define READBYTE(WORD, SBITPOS)    ((WORD >> BITPOS)&255)

#define READWRITEBIT(WORD,SBIT,DBIT)\
                                (WORD=(WORD&~(1<<DBIT ))|(((WORD>>SBITP)&1)<<DBIT))

#define READWRITEBIT2(DWORD,SWORD,SBIT,DBIT)\
                                (DWORD=(DWORD&~(1<<DBIT))|(((SWORD>>SBITP)&1)<<DBIT))


//LCD pin defines

#define LCD_DATA 0 //pin0.0 to pin0.7
#define LCD_RS 15
#define LCD_RW 10
#define LCD_EN 16

//LCD Commands
#define CLEAR_LCD 0x01
#define RET_CUR_HOME 0X02
#define MODE_8BIT_1LINE 0X30
#define MODE_8BIT_2LINE 0X38
#define MODE_4BIT_1LINE 0X20
#define MODE_4BIT_2LINE 0X28
#define DISP_OFF 0X08
#define DISP_ON_CUR_OFF 0X0C
#define DISP_ON_CUR_ON 0X0E
#define DISP_ON_CUR_BLINK 0X0F
#define SHIFT_CUR_RIGHT 0X06
#define GOTO_LINE1_POS0 0X80
#define GOTO_LINE2_POS0 0XC0
#define GOTO_LINE3_POS0 0X94
#define GOTO_LINE4_POS0 0XD4
#define GOTO_CGRAM 0X40

#endif
