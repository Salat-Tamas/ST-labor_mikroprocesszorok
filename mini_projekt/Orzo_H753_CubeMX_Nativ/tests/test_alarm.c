#include "alarm_logic.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void keyseq(AlarmLogic *a, const char *s, uint32_t t) {
    while (*s) alarm_key(a,*s++,t);
}
int main(void) {
    AlarmLogic a;
    uint8_t card[4]={0x12,0x34,0x56,0x78},other[4]={1,2,3,4};
    alarm_init(&a);
    assert(a.state==ST_PAIRING);
    assert(!alarm_pair(&a,card,4,false));
    assert(alarm_pair(&a,card,4,true));
    assert(a.state==ST_DISARMED);
    assert(!alarm_card(&a,other,4,0));
    assert(alarm_card(&a,card,4,0));
    keyseq(&a,"2468#",200u);
    assert(a.state==ST_EXIT_DELAY);
    alarm_tick(&a,5200u);
    assert(a.state==ST_ARMED);
    /* 20 samples establishes initial gravity baseline */
    for (int i=0;i<20;i++) alarm_imu(&a,100,200,16300);
    assert(a.baseline_ready);
    alarm_imu(&a,200,300,16300);
    assert(a.state==ST_ARMED);
    for(int i=0;i<3;i++) alarm_imu(&a,11000,150,13000);
    assert(a.state==ST_ALARM && a.alarm_count==1u);
    assert(alarm_card(&a,card,4,6000));
    keyseq(&a,"2468#",6100u);
    assert(a.state==ST_DISARMED);
    assert(alarm_card(&a,card,4,7000));
    keyseq(&a,"1111#",7200u);
    assert(a.state==ST_DISARMED);
    for(int k=0;k<2;k++) {
        assert(alarm_card(&a,card,4,7300u+1000u*k));
        keyseq(&a,"0000#",7300u+1000u*k);
    }
    assert(a.state==ST_LOCKOUT);
    assert(!alarm_card(&a,card,4,9000u));
    alarm_tick(&a,39000u);
    assert(a.state==ST_DISARMED);
    assert(alarm_card(&a,card,4,40000u));
    alarm_tick(&a,56000u);
    assert(a.state==ST_DISARMED);
    assert(alarm_card(&a,card,4,57000u));
    keyseq(&a,"2468#",57100u);
    alarm_sensor_failure(&a);
    assert(a.state==ST_ALARM);
    puts("PASS: pairing, PIN, arm delay, movement, alarm, disarm, lockout, timeout, IMU fault");
    return 0;
}
