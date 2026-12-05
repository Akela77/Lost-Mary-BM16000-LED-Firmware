#include <stdint.h>
/* Standalone unsigned division helper for Cortex-M0+, no library dependencies. */
uint32_t __aeabi_uidiv(uint32_t n,uint32_t d){
    if(!d)return 0;uint32_t q=0;
    for(unsigned i=32;i!=0;){--i;if((n>>i)>=d){n-=d<<i;q|=1u<<i;}}
    return q;
}

#include <stddef.h>
void __aeabi_memclr4(void *dest, size_t n) {
    unsigned char *p=dest; while(n--) *p++=0;
}
