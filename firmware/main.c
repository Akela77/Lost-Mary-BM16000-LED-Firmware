#include <stdint.h>

#define REG(address) (*(volatile uint32_t *)(address))
#define RCC 0x40021000u
#define GPIOA 0x50000000u
#define GPIOB 0x50000400u
#define GPIOC 0x50000800u
#define MODE 0x00u
#define TYPE 0x04u
#define SPEED 0x08u
#define PULL 0x0Cu
#define INPUT 0x10u
#define SET_RESET 0x18u
#define LED_POWER (1u << 3)
#define LED_DATA (1u << 5)
#define MASK_A 0xFBu
#define MASK_B 0x97u
#define MASK_C 0x02u
#include "lowpower.h"

extern uint32_t ramcode_load[], ramcode_start[], ramcode_end[];
extern uint32_t data_load[], data_start[], data_end[], bss_start[], bss_end[];
extern void author_hal_init(void);
extern void ws2812_frame(volatile uint32_t *bsrr, const uint8_t *frame, const uint8_t *end);

#include "effects.h"
#include "switch.h"
#include "battery.h"
static void delay_ms(unsigned ms)
{
    while (ms--) {
        while (!(REG(0xE000E010u) & (1u << 16))) {}
    }
}

#include "adc.h"

static void configure_inputs(uint32_t port, uint32_t mask)
{
    uint32_t fields = 0;
    for (unsigned pin = 0; pin < 8; ++pin) {
        if (mask & (1u << pin)) fields |= 3u << (pin * 2);
    }
    REG(port + PULL) &= ~fields;
    REG(port + MODE) &= ~fields;
}

/* Default: first position (PB4 low). Reverse build swaps only ON selection. */

static void send(const uint8_t *frame){
    ws2812_frame((volatile uint32_t *)(GPIOB+SET_RESET),frame,frame+FRAME_BYTES);
}
static unsigned next_effect(uint8_t bag[36],unsigned *pos,uint32_t *rng,unsigned last){
    if(*pos>=36u){
        for(unsigned i=0;i<36u;i++)bag[i]=(uint8_t)i;
        for(unsigned i=35u;i>0u;i--){unsigned j=random_below(rng,i+1u);uint8_t tmp=bag[i];bag[i]=bag[j];bag[j]=tmp;}
        if(bag[0]==last){uint8_t tmp=bag[0];bag[0]=bag[1];bag[1]=tmp;}
        *pos=0;
    }return bag[(*pos)++];
}
void Reset_Handler(void){
    __asm volatile("cpsid i");
    const uint32_t *source = ramcode_load;
    for (uint32_t *dest = ramcode_start; dest < ramcode_end; ++dest) *dest = *source++;
    const uint32_t *data_source=data_load;
    for(uint32_t *d=data_start;d<data_end;++d)*d=*data_source++;
    for(uint32_t *d=bss_start;d<bss_end;++d)*d=0;
    __asm volatile("dsb\n isb" ::: "memory");

    /* Genuine SDK SystemInit + HAL_Init, with polling tick adapter. */
    author_hal_init();
    REG(RCC + 0x34u) |= 0x23u;
    (void)REG(RCC + 0x34u);
    configure_inputs(GPIOA, MASK_A);
    configure_inputs(GPIOB, MASK_B);
    configure_inputs(GPIOC, MASK_C);

    // Preload PB3 high (supply off) and PB5 low before enabling outputs.
    REG(GPIOB + SET_RESET) = LED_POWER | (LED_DATA << 16);
    REG(GPIOB + TYPE) &= ~(LED_POWER | LED_DATA);
    REG(GPIOB + SPEED) |= 3u << 10;
    REG(GPIOB + PULL) &= ~((3u << 6) | (3u << 10));
    REG(GPIOB + MODE) = (REG(GPIOB + MODE) & ~((3u << 6) | (3u << 10)))
        | (1u << 6) | (1u << 10);
    /* Active-low switch: weak pull-ups only on PB2/PB4, never SWD. */
    REG(GPIOB + PULL) = (REG(GPIOB + PULL) & ~((3u<<4)|(3u<<8))) | (1u<<4)|(1u<<8);
    /* PB1 status input: pull up for open-drain active-low, down for active-high. */
    REG(GPIOB+PULL)=(REG(GPIOB+PULL)&~(3u<<2))|((USB_ACTIVE_HIGH?2u:1u)<<2);
    for(unsigned i=0;i<ADC_DIAG_WORDS;i++)ADC_DIAG[i]=0;
    ADC_DIAG[0]=ADC_DIAG_MAGIC;
    /* Initial reset recovery window: SWD remains available before STOP. */
    delay_ms(4000);
    uint8_t frame[FRAME_BYTES],bag[EFFECTS];
    struct switch_state sw={0xFFFFFFFFu,0xFFFFFFFFu,0};
    unsigned bagpos=EFFECTS,effect=255,age=0,duration=625,on=0;
    unsigned known=0,indicator=BATTERY_TICKS,mv=0,powered=0;
    unsigned usb=0,usb_count=0,usb_candidate=0,charge_age=0;
    uint32_t rng=0x9E3779B9u,seed=1;
    for(;;){
        unsigned pins=REG(GPIOB+INPUT),raw=pins&SWITCH_MASK;
        unsigned u=usb_active(pins);
        if(u!=usb_candidate){usb_candidate=u;usb_count=1;}
        else if(usb_count<3u)++usb_count;
        if(usb_count==3u && usb!=u){usb=u;charge_age=0;}
        ADC_DIAG[8]=pins;ADC_DIAG[9]=usb;

        (void)switch_update(&sw,raw);
        if(switch_valid(sw.stable)){
            unsigned want=sw.stable==ON_RAW;
            if((known && want!=on) || (!known && want)){
                /* Measure with the LED supply off in either direction. */
                if(powered){
                    for(unsigned i=0;i<FRAME_BYTES;i++)frame[i]=0;
                    send(frame);delay_ms(2);
                    REG(GPIOB+SET_RESET)=LED_POWER|(LED_DATA<<16);
                    powered=0;
                }
                delay_ms(20);
                mv=read_battery_mv();
                REG(GPIOB+SET_RESET)=LED_POWER<<16;
                delay_ms(30);powered=1;
                indicator=0;age=duration;
            }
            known=1;on=want;
        }
        if(usb && indicator>=BATTERY_TICKS){
            if(charge_age==0u || charge_age%160u==0u){
                if(powered){for(unsigned i=0;i<FRAME_BYTES;i++)frame[i]=0;send(frame);delay_ms(2);REG(GPIOB+SET_RESET)=LED_POWER|(LED_DATA<<16);powered=0;}
                delay_ms(20);mv=read_battery_mv();
                REG(GPIOB+SET_RESET)=LED_POWER<<16;delay_ms(30);powered=1;
            }
            charge_frame(mv,charge_age,frame);send(frame);++charge_age;delay_ms(32);continue;
        }
        if(indicator<BATTERY_TICKS){
            battery_frame(mv,indicator,frame);
            send(frame);++indicator;delay_ms(BATTERY_TICK_MS);continue;
        }
        if(!on){
            if(powered){
                for(unsigned i=0;i<FRAME_BYTES;i++)frame[i]=0;
                send(frame);delay_ms(2);
                REG(GPIOB+SET_RESET)=LED_POWER|(LED_DATA<<16);
                powered=0;
            }
            if(!u && sw.stable==OFF_RAW && raw==OFF_RAW && !(REG(0xE000EDF0u)&1u)){
                stop_until_switch();
                sw.stable=sw.candidate=0xFFFFFFFFu;sw.count=0;
            }
            delay_ms(32);continue;
        }
        if(age>=duration){
            effect=next_effect(bag,&bagpos,&rng,effect);seed=rng_next(&rng);
            duration=625u+random_below(&rng,626u);age=0;
        }
        render(effect,age,seed,frame);
        /* Fade via black, never blend two dense patterns together. */
        unsigned remain=duration-age;
        unsigned level=age<8u?age:remain<8u?remain:8u;
        for(unsigned i=0;i<FRAME_BYTES;i++)frame[i]=(uint8_t)(((unsigned)frame[i]*level)>>3);
        send(frame);++age;delay_ms(32);
    }
}

void Default_Handler(void) { for (;;) {} }

__attribute__((section(".vectors"), used))
const uintptr_t vectors[16] = {
    0x20000C00u, (uintptr_t)Reset_Handler, (uintptr_t)Default_Handler,
    (uintptr_t)Default_Handler, 0, 0, 0, 0, 0, 0, 0,
    (uintptr_t)Default_Handler, 0, 0, (uintptr_t)Default_Handler,
    (uintptr_t)Default_Handler,
};
