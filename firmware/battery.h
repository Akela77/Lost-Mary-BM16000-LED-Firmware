#ifndef BATTERY_H
#define BATTERY_H
#include <stdint.h>
#define BATTERY_TICKS 100u
#define BATTERY_TICK_MS 30u
/* Nominal VREFINT: no calibrated battery sense or SOC model. */
static unsigned battery_mv(unsigned adc){
    if(adc<1000u || adc>2100u)return 0u;
    unsigned mv=(4914000u+adc/2u)/adc;
    return mv>=2500u && mv<=4400u?mv:0u;
}
/* GRB order; violet means ADC invalid, not a battery level. */
static void battery_frame(unsigned mv,unsigned tick,uint8_t *f){
    unsigned r=0,g=0,b=0;
    if(mv==0u){r=18;b=18;}
    else if(mv>=4100u)b=48;
    else if(mv>=3850u)g=48;
    else if(mv>=3650u){r=48;g=40;}
    else if(mv>=3450u){r=48;g=13;}
    else if(mv>=3300u)r=48;
    else if((tick/10u)%2u==0u)r=48;
    for(unsigned i=0;i<9u;i++){f[i*3u]=(uint8_t)g;f[i*3u+1u]=(uint8_t)r;f[i*3u+2u]=(uint8_t)b;}
}
/* Sparse breathing comet: same RGB as the battery indicator. */
static void charge_frame(unsigned mv,unsigned tick,uint8_t *f){
    battery_frame(mv,tick,f);
    unsigned head=(tick/4u)%9u;
    for(unsigned i=0;i<9u;i++){
        unsigned d=(head+9u-i)%9u;
        unsigned scale=d==0?8u:d==1?4u:d==2?1u:0u;
        for(unsigned j=0;j<3u;j++)f[i*3u+j]=(uint8_t)((f[i*3u+j]*scale)>>3);
    }
}
#endif
