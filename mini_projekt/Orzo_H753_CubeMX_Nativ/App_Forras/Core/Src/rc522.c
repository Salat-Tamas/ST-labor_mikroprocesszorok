#include "rc522.h"
#include "hw.h"
#define COM_REG      0x01u
#define COM_IRQ      0x04u
#define DIV_IRQ      0x05u
#define ERROR_REG    0x06u
#define FIFO_DATA    0x09u
#define FIFO_LEVEL   0x0Au
#define CONTROL_REG  0x0Cu
#define BITFRAMING   0x0Du
#define TXCONTROL    0x14u
#define VERSION_REG  0x37u
#define CRC_L        0x22u
#define CRC_H        0x21u
static void wr(uint8_t addr, uint8_t val) {
    hw_rfid_cs(true);
    (void)hw_spi_byte((uint8_t)((addr<<1u)&0x7Eu));
    (void)hw_spi_byte(val);
    hw_rfid_cs(false);
}
static uint8_t rd(uint8_t addr) {
    hw_rfid_cs(true);
    (void)hw_spi_byte((uint8_t)(0x80u|((addr<<1u)&0x7Eu)));
    uint8_t v=hw_spi_byte(0x00u);
    hw_rfid_cs(false);
    return v;
}
static bool wait_flag(uint8_t reg, uint8_t mask, uint32_t timeout) {
    uint32_t t=hw_millis();
    while (!(rd(reg) & mask)) {
        if ((uint32_t)(hw_millis()-t)>timeout) return false;
    }
    return true;
}
bool rc522_init(void) {
    wr(COM_REG,0x0Fu);  /* SoftReset */
    hw_delay_ms(50u);
    uint8_t version=rd(VERSION_REG);
    if (version==0x00u || version==0xFFu) return false;
    wr(0x2Au,0x8Du); wr(0x2Bu,0x3Eu);
    wr(0x2Cu,0x00u); wr(0x2Du,0x1Eu);
    wr(0x15u,0x40u); wr(0x11u,0x3Du);
    if (!(rd(TXCONTROL)&0x03u)) wr(TXCONTROL,(uint8_t)(rd(TXCONTROL)|0x03u));
    return true;
}
static bool transceive(const uint8_t *tx, uint8_t txlen, uint8_t lastbits,
                       uint8_t *rx, uint8_t rxsize, uint8_t *rxlen, uint8_t *validbits) {
    wr(COM_REG,0u);
    wr(COM_IRQ,0x7Fu);
    wr(FIFO_LEVEL,0x80u);
    for (uint8_t i=0; i<txlen; ++i) wr(FIFO_DATA,tx[i]);
    wr(BITFRAMING,(uint8_t)(lastbits & 7u));
    wr(COM_REG,0x0Cu);
    wr(BITFRAMING,(uint8_t)(0x80u|(lastbits&7u)));
    uint32_t start=hw_millis();
    for (;;) {
        uint8_t irq=rd(COM_IRQ);
        if (irq&0x01u) return false;
        if (irq&0x30u) break;
        if ((uint32_t)(hw_millis()-start)>40u) return false;
    }
    if (rd(ERROR_REG)&0x1Bu) return false; /* Protocol/Parity/Collision/Overflow */
    uint8_t n=rd(FIFO_LEVEL);
    if (n==0 || n>rxsize) return false;
    *validbits=(uint8_t)(rd(CONTROL_REG)&0x07u);
    for (uint8_t i=0; i<n; ++i) rx[i]=rd(FIFO_DATA);
    *rxlen=n;
    return true;
}
static bool crc_a(const uint8_t *data, uint8_t n, uint8_t crc[2]) {
    wr(COM_REG,0u);
    wr(DIV_IRQ,0x04u);  /* clear CRC IRQ */
    wr(FIFO_LEVEL,0x80u);
    for (uint8_t i=0; i<n; ++i) wr(FIFO_DATA,data[i]);
    wr(COM_REG,0x03u);
    if (!wait_flag(DIV_IRQ,0x04u,40u)) return false;
    wr(COM_REG,0u);
    crc[0]=rd(CRC_L); crc[1]=rd(CRC_H);
    return true;
}
/* Robust cascade-level anticollision + SELECT. */
static bool select_level(uint8_t sel, uint8_t out[4], uint8_t *sak) {
    uint8_t anticoll[2]={sel,0x20u};
    uint8_t rx[10],rxlen=0,bits=0;
    if (!transceive(anticoll,2u,0u,rx,10u,&rxlen,&bits) || rxlen!=5u || bits!=0u)
        return false;
    if ((uint8_t)(rx[0]^rx[1]^rx[2]^rx[3])!=rx[4]) return false;
    uint8_t packet[9]={sel,0x70u};
    for (uint8_t i=0; i<5; ++i) packet[2+i]=rx[i];
    if (!crc_a(packet,7u,&packet[7])) return false;
    if (!transceive(packet,9u,0u,rx,10u,&rxlen,&bits) || rxlen!=3u || bits!=0u)
        return false;
    uint8_t crc[2];
    if (!crc_a(rx,1u,crc) || crc[0]!=rx[1] || crc[1]!=rx[2]) return false;
    *sak=rx[0];
    for (uint8_t i=0; i<4; ++i) out[i]=packet[2+i];
    return true;
}
bool rc522_uid(uint8_t *uid, uint8_t *len) {
    if (!uid || !len) return false;
    uint8_t request=0x26u,rx[10],n=0,bits=0;
    if (!transceive(&request,1u,7u,rx,10u,&n,&bits) || n!=2u || bits!=0u)
        return false;
    uint8_t out[4],sak=0;
    if (!select_level(0x93u,out,&sak)) return false;
    uint8_t count=0;
    if (out[0]==0x88u) {for(uint8_t i=1;i<4;i++) uid[count++]=out[i];}
    else {for(uint8_t i=0;i<4;i++) uid[count++]=out[i];}
    if (sak&0x04u) {
        if (!select_level(0x95u,out,&sak)) return false;
        if (out[0]==0x88u) {for(uint8_t i=1;i<4;i++) uid[count++]=out[i];}
        else {for(uint8_t i=0;i<4;i++) uid[count++]=out[i];}
        if (sak&0x04u) {
            if (!select_level(0x97u,out,&sak)) return false;
            for(uint8_t i=0;i<4;i++) uid[count++]=out[i];
        }
    }
    if (count!=4u && count!=7u && count!=10u) return false;
    *len=count;
    return true;
}
