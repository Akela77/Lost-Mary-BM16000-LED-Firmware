#ifndef EFFECTS_H
#define EFFECTS_H
#include <stdint.h>
#define NLED 9u
#define FRAME_BYTES (NLED*3u)
#define BRIGHTNESS 80u
#define EFFECTS 36u
#define STEP 5u
static uint32_t rng_next(uint32_t *s){uint32_t x=*s;x^=x<<13;x^=x>>17;x^=x<<5;return *s=x?x:0x9E3779B9u;}
static unsigned random_below(uint32_t *s,unsigned n){return ((rng_next(s)&65535u)*n)>>16;}
static unsigned wrap9(unsigned n){return n%9u;}
/* GRB order, same as the verified R1/R5 driver. Pure colours, no blue bias. */
static const uint8_t colors[6][3]={{0,255,0},{255,0,0},{0,0,255},{180,255,0},{0,255,200},{255,0,255}};
static void pixel(uint8_t *f,unsigned i,unsigned c,unsigned level){
    for(unsigned k=0;k<3;k++) f[i*3u+k]=(uint8_t)(((unsigned)colors[c][k]*level+127u)/255u);
}
static unsigned ringdist(unsigned a,unsigned b){unsigned d=a>b?a-b:b-a;return d>4u?9u-d:d;}
static void pattern(unsigned family,unsigned color,unsigned step,unsigned start,uint8_t *f){
    for(unsigned k=0;k<FRAME_BYTES;k++)f[k]=0;
    unsigned h=wrap9(step+start);
    if(family==1u)h=wrap9(9u+start-wrap9(step));
    if(family==3u){unsigned p=(step+start)%16u;h=p>8u?16u-p:p;}
    for(unsigned i=0;i<NLED;i++){
        unsigned d=ringdist(i,h), v=0, c=color;
        switch(family){
        case 0: case 1: { /* directional comet, two short trailing pixels */
            unsigned tail=family==0u?wrap9(h+9u-i):wrap9(i+9u-h);
            v=tail==0u?80u:tail==1u?32u:tail==2u?9u:0u;break;}
        case 2: /* one wave with two tails, four dark pixels */
            v=d==0u?80u:d==1u?30u:d==2u?7u:0u;break;
        case 3: { /* bouncing scanner, no wrap-around tail */
            unsigned q=i>h?i-h:h-i;v=q==0u?80u:q==1u?22u:0u;break;}
        case 4: /* two opposite contrasting colour heads, short tails */
            if(d==0u)v=80u;else if(wrap9(h+9u-i)==1u)v=17u;
            {unsigned h2=wrap9(h+4u), q=wrap9(h2+9u-i);if(q<2u){v=q==0u?80u:17u;c=5u-color;}}break;
        default: { /* sparse rainbow; three distinct colour heads separated by black */
            static const uint8_t rainbow[6]={0,3,1,5,2,4};
            unsigned rot=(color&1u)?wrap9(9u-wrap9(step)):wrap9(step);
            unsigned q=wrap9(i+9u-rot);if(q%3u==0u){v=80u;c=rainbow[(q/3u*2u+color+(step/9u))%6u];}break;}
        }
        pixel(f,i,c,v);
    }
}
static void render(unsigned id,uint32_t t,uint32_t seed,uint8_t *frame){
    uint8_t a[FRAME_BYTES],b[FRAME_BYTES];unsigned family=id/6u,c=id%6u;
    unsigned step=t/STEP,frac=t%STEP,start=seed%9u;
    pattern(family,c,step,start,a);pattern(family,c,step+1u,start,b);
    for(unsigned k=0;k<FRAME_BYTES;k++)frame[k]=(uint8_t)(((unsigned)a[k]*(STEP-frac)+(unsigned)b[k]*frac+STEP/2u)/STEP);
}
#endif
