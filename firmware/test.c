#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "effects.h"
#include "switch.h"
int main(void){
    unsigned n=0, maxlit[6]={0};uint8_t f[27];
    for(unsigned id=0;id<EFFECTS;id++)for(unsigned seed=0;seed<9;seed++)for(unsigned t=0;t<1280;t++){
        memset(f,255,sizeof f);render(id,t,seed,f);unsigned lit=0,peak=0;
        for(unsigned j=0;j<NLED;j++){
            unsigned a=f[3*j],b=f[3*j+1],c=f[3*j+2];
            assert(a<=BRIGHTNESS&&b<=BRIGHTNESS&&c<=BRIGHTNESS);
            unsigned m=a>b?a:b;m=m>c?m:c;if(m)lit++;if(m>peak)peak=m;
            if(id<24)for(unsigned k=0;k<3;k++)if(!colors[id%6][k])assert(f[3*j+k]==0);
        }
        assert(peak>=40&&lit<=6&&lit>=1);
        if(lit>maxlit[id/6])maxlit[id/6]=lit;
        ++n;
    }
    for(unsigned c=0;c<6;c++){
        pattern(0,c,0,0,f);assert(f[0]==(colors[c][0]*80u+127u)/255u);assert(f[1]==(colors[c][1]*80u+127u)/255u);assert(f[2]==(colors[c][2]*80u+127u)/255u);
    }
    unsigned states[]={0,4,16,20};
    for(unsigned i=0;i<4;i++)for(unsigned j=0;j<4;j++){
        struct switch_state s={0xffffffffu,0xffffffffu,0};
        for(unsigned k=0;k<4;k++)assert(!switch_update(&s,states[i]));
        assert(!switch_update(&s,states[j]));assert(!switch_update(&s,states[j]));
        assert(switch_update(&s,states[j])==(i!=j));assert(!switch_update(&s,states[j]));
        assert(s.stable==states[j]);++n;
    }
    struct switch_state s={0xffffffffu,0xffffffffu,0};
    for(unsigned k=0;k<50;k++)assert(!switch_update(&s,(k&1)?4:16));
    assert(!switch_valid(0)&&switch_valid(4)&&switch_valid(16)&&!switch_valid(20));
    printf("PASS %u cases; maximum lit pixels per family: ",n);for(unsigned i=0;i<6;i++)printf("%u ",maxlit[i]);puts("");
}
