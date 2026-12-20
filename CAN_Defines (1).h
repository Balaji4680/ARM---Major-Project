// CAN ID DEFINITIONS

#define ACCIDENT_WARNING  0x080
#define ENGINE_OVER_HEAT  0x100
#define LOW_FUEL          0x110
#define TEMP_and_FUEL     0x200
#define ACCEL_DATA        0x210

#define NODE1_STATUS      0x700
#define NODE2_STATUS      0x701
#define NODE3_STATUS      0x702

//CAN Defines
#define FOSC 12000000
#define CCLK (FOSC*5)
#define PCLK (CCLK/4)
#define Quanta 15
#define BitRate 125000
#define BRP (PCLK/(BitRate*Quanta))

#define SamplePoint (unsigned int)(0.7*Quanta)
#define TSEG1 (SamplePoint - 1)
#define TSEG2 (Quanta-1-TSEG1)
#define SJW (TSEG2>=5)?4:(TSEG2-1)

//defines for CxMOD sfr
#define RM_BIT 0

//defines for CxCMR sfr
#define TR_BIT 0
#define RRB_BIT 2
#define STB1_BIT 5

//defines for CxGSR sfr
#define TCS_BIT 3
#define TBS_BIT 2
#define RBS_BIT 0

//defines for CxBTR sfr
#define BRP_BITS 0
#define SJW_BITS 14
#define TSEG1_BITS 16
#define TSEG2_BITS 20
#define SAM_BIT 23

//defines for CxRFS sfr
#define FF_BIT 31
#define RTR_BIT 30
#define DLC_BITS 16

//defines for AFMR sfr
#define ACCOFF_BIT 0
#define ACCBP_BIT 1

//defines for CAN1 Tx/Rx pins
#define TD1_PIN
#define RD1_PIN 25

//define for CAN1 pin function
#define RD1_PIN_FUNC 0x00040000
#define BTRLVAL (((TSEG2 - 1)<<TSEG2_BITS)| \
                ((TSEG1 - 1)<<TSEG1_BITS) | \
                ((SJW - 1)<<SJW_BITS) | ((BRP - 1)))

