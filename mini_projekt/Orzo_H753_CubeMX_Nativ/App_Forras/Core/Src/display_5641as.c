/* 5641AS = kozos katodos, 12 labas 4x7 szegmenses kijelzo.
 * Segmentek:  PE8=A, PE9=B, PE10=C, PE11=D, PE12=E, PE13=F, PE14=G, PE15=DP
 * Szamjegyek: PF6=DIG1, PF7=DIG2, PF8=DIG3, PF9=DIG4
 * FONTOS: minden szegmens egyedi 330 ohmos ellenallassal,
 * minden DIG NPN tranzisztoron keresztul GND-re, bazis 1kohm.
 */
#include "display_5641as.h"
#include "config.h"
#include "stm32h7xx_hal.h"

#if APP_USE_5641AS
static volatile uint8_t glyphs[4];
static uint8_t active_digit;
static uint8_t encode(char c) {
    /* bit0=A ... bit6=G; bit7=DP */
    switch(c) {
    case '0':return 0x3Fu; case '1':return 0x06u;
    case '2':return 0x5Bu; case '3':return 0x4Fu;
    case '4':return 0x66u; case '5':return 0x6Du;
    case '6':return 0x7Du; case '7':return 0x07u;
    case '8':return 0x7Fu; case '9':return 0x6Fu;
    case 'A':return 0x77u; case 'b':return 0x7Cu;
    case 'C':return 0x39u; case 'd':return 0x5Eu;
    case 'E':return 0x79u; case 'F':return 0x71u;
    case 'H':return 0x76u; case 'I':return 0x06u;
    case 'L':return 0x38u; case 'n':return 0x54u;
    case 'o':return 0x5Cu; case 'P':return 0x73u;
    case 'r':return 0x50u; case 'S':return 0x6Du;
    case 'U':return 0x3Eu; case 't':return 0x78u;
    case '-':return 0x40u; case '_':return 0x08u;
    default:return 0x00u;
    }
}
static void write4(const char text[4]) {
    /* 4 bájt atomikus frissítése a multiplex megszakításhoz képest. */
    uint8_t temp[4];
    for(int i=0;i<4;i++) temp[i]=encode(text[i]);
    __disable_irq();
    for(int i=0;i<4;i++) glyphs[i]=temp[i];
    __enable_irq();
}
void display_init(void) {
    GPIOF->BSRR=((uint32_t)(GPIO_PIN_6|GPIO_PIN_7|GPIO_PIN_8|GPIO_PIN_9)<<16u);
    GPIOE->BSRR=((uint32_t)0xFF00u<<16u);
    write4("P AI");
}
void display_show_state(const AlarmLogic *a,uint32_t now_ms) {
    char t[4]={' ',' ',' ',' '};
    switch (a->state) {
    case ST_PAIRING:   t[0]='P';t[1]='A';t[2]='I';t[3]='r';break;
    case ST_DISARMED:  t[0]='o';t[1]='F';t[2]='F';break;
    case ST_PIN:       t[0]='P';t[1]='I';t[2]='n';t[3]=(char)('0'+a->pin_len);break;
    case ST_EXIT_DELAY: {
        uint32_t sec= a->deadline_ms>now_ms? (a->deadline_ms-now_ms+999u)/1000u : 0u;
        if (sec>99u) sec=99u;
        t[0]='E';t[1]='-';t[2]=(char)('0'+sec/10u);t[3]=(char)('0'+sec%10u);
        break;
    }
    case ST_ARMED:  t[0]='A';t[1]='r';t[2]='n';t[3]='d';break;
    case ST_ALARM:  t[0]='A';t[1]='L';t[2]='A';t[3]='r';break;
    case ST_LOCKOUT: t[0]='L';t[1]='o';t[2]='C';t[3]='-';break;
    default:break;
    }
    write4(t);
}
void display_mux_tick(void) {
    const uint32_t digit_mask=GPIO_PIN_6|GPIO_PIN_7|GPIO_PIN_8|GPIO_PIN_9;
    GPIOF->BSRR=(digit_mask<<16u);   /* mind a 4 kózos katód ki */
    uint32_t mask=(uint32_t)glyphs[active_digit]<<8u;
    GPIOE->BSRR=mask | ((uint32_t)(0xFF00u & ~mask)<<16u);
    GPIOF->BSRR=(uint32_t)(GPIO_PIN_6 << active_digit); /* NPN aktív HIGH */
    active_digit=(uint8_t)((active_digit+1u)&3u);
}
#else
void display_init(void) { }
void display_show_state(const AlarmLogic *a,uint32_t now_ms) {(void)a;(void)now_ms;}
void display_mux_tick(void) { }
#endif
