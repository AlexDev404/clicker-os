#ifndef __IO_ETH_H
#define __IO_ETH_H

//completely lifted from Mobius...

#define COMMAND                 0
#define PAGESTART               1
#define PAGESTOP                2
#define BOUNDARY                3
#define TRANSMITSTATUS          4
#define TRANSMITPAGE            4
#define TRANSMITBYTECOUNT0      5
#define NCR                     5
#define TRANSMITBYTECOUNT1      6
#define INTERRUPTSTATUS         7
#define CURRENT                 7       /* in page 1 */
#define REMOTESTARTADDRESS0     8
#define CRDMA0                  8
#define REMOTESTARTADDRESS1     9
#define CRDMA1                  9
#define REMOTEBYTECOUNT0        10
#define REMOTEBYTECOUNT1        11
#define RECEIVESTATUS           12
#define RECEIVECONFIGURATION    12
#define TRANSMITCONFIGURATION   13
#define FAE_TALLY               13
#define DATACONFIGURATION       14
#define CRC_TALLY               14
#define INTERRUPTMASK           15
#define MISS_PKT_TALLY          15
#define IOPORT                  16
#define PSTART                  0x46
#define PSTOP                   0x80
#define TRANSMITBUFFER          0x40

/* Bits in PGX_CR - Command Register */
#define CR_STP                  0x01    /* Stop chip */
#define CR_STA                  0x02    /* Start chip */
#define CR_TXP                  0x04    /* Transmit a frame */
#define CR_RD0                  0x08    /* Remote read */
#define CR_RD1                  0x10    /* Remote write */
#define CR_RD2                  0x20    /* Abort/complete remote DMA */
#define CR_PAGE0                0x00    /* Select page 0 of chip registers */
#define CR_PAGE1                0x40    /* Select page 1 of chip registers */
#define CR_PAGE2                0x80    /* Select page 2 of chip registers */

#define rcr                     0       /* value for Recv config. reg */
#define tcr                     0       /* value for trans. config. reg */
#define dcr                     0x58    /* value for data config. reg */
#define imr                     0x7f /*0x4b*/    /* value for intr. mask reg */

#endif
