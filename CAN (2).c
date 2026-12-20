#include<lpc21xx.h>
#include "types.h"
#include "CAN.h"
#include "CAN_Defines.h"
#include "delay.h"

void Init_CAN1(void)
{
        //PINSEL1 &= ~(3<<((25-16)*2));
        PINSEL1 |= RD1_PIN_FUNC;
        C1MOD |= 1<<RM_BIT;
        AFMR &= ~(1<<ACCOFF_BIT);
        AFMR |= 1<<ACCBP_BIT;
        C1BTR = BTRLVAL;
        C1MOD &= ~(1<<RM_BIT);
}

void CAN1_Tx(CANF TxF)
{
        while(((C1GSR>>TBS_BIT)&1)==0);
        C1TID1 = TxF.id;
        C1TFI1 = (TxF.bitF.rtr << RTR_BIT) | (TxF.bitF.dlc << DLC_BITS);
        if(TxF.bitF.rtr == 0)
        {
                C1TDA1 = TxF.data[0];
                C1TDB1 = TxF.data[1];
        }

        C1CMR = (1<<STB1_BIT)|(1<<TR_BIT);
        while(((C1GSR>>TCS_BIT)&1)==0);
}

void CAN1_Rx(CANF *RxF)
{
        while(((C1GSR >> RBS_BIT)&1)==0);
        RxF->id = C1RID;
        RxF->bitF.rtr = (C1RFS>>RTR_BIT)&1;
        RxF->bitF.dlc = (C1RFS>>DLC_BITS)&0xf;

        if(RxF->bitF.rtr == 0)
        {
                RxF->data[0] = C1RDA;
                RxF->data[1] = C1RDB;
        }
        C1CMR |= 1<<RRB_BIT;
}
