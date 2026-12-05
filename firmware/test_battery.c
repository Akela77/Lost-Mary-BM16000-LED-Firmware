#include <assert.h>
#include <stdio.h>
#include "battery.h"
int main(void){
    const unsigned mv[]={0,3299,3300,3449,3450,3649,3650,3849,3850,4099,4100,4200};
    const unsigned rgb[][3]={{18,0,18},{48,0,0},{48,0,0},{48,0,0},{48,13,0},{48,13,0},{48,40,0},{48,40,0},{0,48,0},{0,48,0},{0,0,48},{0,0,48}};
    unsigned n=0;
    assert(BATTERY_TICKS*BATTERY_TICK_MS==3000u);
    for(unsigned i=0;i<sizeof mv/sizeof mv[0];i++)for(unsigned t=0;t<BATTERY_TICKS;t++){
        uint8_t f[27];battery_frame(mv[i],t,f);
        unsigned scale=(i==1 && (t/10u)%2u)?0u:1u;
        for(unsigned j=0;j<9;j++){assert(f[j*3]==rgb[i][1]*scale);assert(f[j*3+1]==rgb[i][0]*scale);assert(f[j*3+2]==rgb[i][2]*scale);}n++;
    }
    assert(battery_mv(0)==0&&battery_mv(4095)==0&&battery_mv(1000)==0&&battery_mv(2100)==0);
    assert(battery_mv(1170)==4200&&battery_mv(1489)==3300);
    unsigned m=0;
    for(unsigned i=0;i<sizeof mv/sizeof mv[0];i++)for(unsigned t=0;t<720u;t++){
        uint8_t f[27],b[27];battery_frame(mv[i],t,b);charge_frame(mv[i],t,f);
        unsigned lit=0,head=(t/4u)%9u;
        for(unsigned j=0;j<9;j++){
            unsigned d=(head+9u-j)%9u,scale=d==0?8u:d==1?4u:d==2?1u:0u;
            for(unsigned k=0;k<3;k++)assert(f[3*j+k]==(b[3*j+k]*scale)/8u);
            lit+=(f[3*j]||f[3*j+1]||f[3*j+2]);
        }assert(lit<=3);m++;
    }
    printf("PASS %u charge frames\n",m);
    printf("PASS %u battery frames; 3000 ms nominal timing; conversion and boundary checks\n",n);
}
