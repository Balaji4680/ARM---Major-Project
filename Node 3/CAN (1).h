#ifndef __CAN_H__
#define __CAN_H__
#include "types.h"


typedef struct CANFRAME
{
        u32 id;
        struct bitfield
        {
                u32 rtr:1;
                u32 dlc:4;
        }bitF;
        u32 data[2];

}CANF;

void Init_CAN1(void);
void CAN1_Tx(CANF);
void CAN1_Rx(CANF *);

#endif
