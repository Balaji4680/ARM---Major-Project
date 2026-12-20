/* Node2_Tx.c - Accident Detection Node (LPC2129 + MMA7660 + MCP2551) */
#include <lpc21xx.h>
#include "types.h"
#include "CAN.h"
#include "MMA7660.h"
#include "delay.h"


/* ---------- CAN IDs (PDF section 11) ---------- */
#define ID_ACCIDENT      0x080   /* DLC 1: 0=Clear, 1=Accident, 2=Abnormal movement */
#define ID_NODE2_STATUS  0x701   /* DLC 2: status, rolling counter                  */

/* ---------- Warning codes ---------- */
#define WARN_CLEAR       0
#define WARN_ACCIDENT    1
#define WARN_MOVEMENT    2

/* ---------- Timing (PDF section 14) ---------- */
#define SAMPLE_MS        50      /* MMA7660 sampling                */
#define ACCEL_TX_TICKS   4       /* 4 x 50 ms = 200 ms              */
#define STATUS_TX_TICKS  20      /* 20 x 50 ms = 1 s                */
#define NODE_STATUS_OK   0x01

/* ---------- Demonstration thresholds (raw counts, 21.33 counts = 1 g) ---------- */
#define SHAKE_LIMIT      18      /* about 1.3 g on any axis -> accident          */
#define OVERTURN_Z      (-14)    /* Z strongly negative = upside down -> accident */
#define TILT_LIMIT       14      /* about 0.65 g on X or Y -> abnormal tilt      */
#define CONFIRM_COUNT    3       /* same result 3 samples in a row (150 ms)      */

#define ABS(v)  (((v) < 0) ? -(v) : (v))

static void Send_Frame(u32 id, u32 dlc, u32 d0)
{
        CANF f;
        f.id = id;
        f.bitF.rtr = 0;
        f.bitF.dlc = dlc;
        f.data[0] = d0;
        f.data[1] = 0;
        CAN1_Tx(f);
}

static u8 Evaluate_Warning(s8 x, s8 y, s8 z)
{
        if (ABS(x) >= SHAKE_LIMIT || ABS(y) >= SHAKE_LIMIT ||
            ABS(z) >= 12 || z <= OVERTURN_Z)
                return WARN_ACCIDENT;

        if (ABS(x) >= TILT_LIMIT || ABS(y) >= TILT_LIMIT)
                return WARN_MOVEMENT;

        return WARN_CLEAR;
}

int main(void)
{
        s8 x=0, y=0, z=0;
        u8 candidate, lastCandidate = WARN_CLEAR;
        u8 sameCount = 0;
        u8 confirmed = WARN_CLEAR;
        u8 prevConfirmed = WARN_CLEAR;
        u8 accelTick = 0, statusTick = 0;
        u8 rollCnt = 0;

        /* Initialize I2C and CAN */ 
        i2c_init();
        /* Configure MMA7660 */
        mma_init();
        Init_CAN1();

        while (1)
        {
                /* Read X, Y, Z (getaxis already rejects Alert-flagged reads) */
                x = getaxis(xaxis);
                y = getaxis(yaxis);
                
                /* Z raw value is -18 when the board is flat and still (no tilt/shake).
                      +18 is an offset, so Z reads 0 at rest and changes only when the MMA moves. */
                z = (getaxis(zaxis) + 18);

                /* Detect abnormal movement / tilt with confirmation */
                candidate = Evaluate_Warning(x, y, z);
                if (candidate == lastCandidate)
                {
                        if (sameCount < CONFIRM_COUNT)
                                sameCount++;
                }
                else
                {
                        lastCandidate = candidate;
                        sameCount = 1;
                }
                if (sameCount >= CONFIRM_COUNT)
                        confirmed = candidate;

                /* Warning frame 0x080: on event (state change) */
                if (confirmed != prevConfirmed)
                {
                        Send_Frame(ID_ACCIDENT, 1, confirmed);
                        prevConfirmed = confirmed;
                }

                /* periodic warning refresh every 200 ms while a warning is active */
                if (++accelTick >= ACCEL_TX_TICKS)
                {
                        accelTick = 0;

                        if (confirmed != WARN_CLEAR)
                                Send_Frame(ID_ACCIDENT, 1, confirmed);
                }

                /* Node-Status 0x701 every 1 s: byte0 = status, byte1 = rolling counter */
                if (++statusTick >= STATUS_TX_TICKS)
                {
                        statusTick = 0;
                        Send_Frame(ID_NODE2_STATUS, 2,
                                   NODE_STATUS_OK | ((u32)rollCnt << 8));
                        rollCnt++;      /* u8 wraps 255 -> 0 */
                }

                delay_ms(SAMPLE_MS);
        }
}
