#ifndef LOWPOWER_H
#define LOWPOWER_H
/* PY32F002B RM v1.0, sections 6, 8, 11. Only normal R6 polarity. */
#define ON_RAW (1u<<2)
#define OFF_RAW (1u<<4)
#define WAKE_PIN (1u<<4)
#define USB_PIN (1u<<1)
#ifndef USB_ACTIVE_HIGH
#define USB_ACTIVE_HIGH 0
#endif
#define WAKE_PINS (WAKE_PIN|USB_PIN)
static unsigned usb_active(unsigned raw){return ((raw&USB_PIN)!=0u)==USB_ACTIVE_HIGH;}
#define EXTI 0x40021800u
#define PWR 0x40007000u
#define SYST_CSR 0xE000E010u
#define SYST_CVR 0xE000E018u
#define SCB_SCR 0xE000ED10u
#define PWR_CLK (1u<<28)
#define LPR_MASK (3u<<14)
#define LPR_ENABLE (1u<<14)
#define UNUSED_A_FIELDS 0xFFCFu /* PA0,1,3..7; exclude PA2 */
#define UNUSED_B_FIELDS 0xC033u /* PB0,2,7; PB1 retained for USB wake */
#define UNUSED_C_FIELDS 0x000Cu /* PC1; exclude PC0 */
static void stop_until_switch(void){
    const uint32_t ma=REG(GPIOA+MODE),mb=REG(GPIOB+MODE),mc=REG(GPIOC+MODE);
    const uint32_t pb=REG(GPIOB+PULL);
    const uint32_t apb=REG(RCC+0x3Cu);
    REG(RCC+0x3Cu)=apb|PWR_CLK;
    (void)REG(RCC+0x3Cu);
    const uint32_t pwr=REG(PWR);
    const uint32_t scr=REG(SCB_SCR);
    /* Stop clock and clear any SysTick pending state; no periodic wakes. */
    REG(SYST_CSR)=0;
    REG(0xE000ED04u)=1u<<25;
    /* Disable digital inputs on unused pins, including grounded PB2.
       PB4 retains pull-up, PB3 stays high, PB5 stays low. */
    REG(GPIOB+PULL)=pb&~(3u<<4);
    REG(GPIOA+MODE)=ma|UNUSED_A_FIELDS;
    REG(GPIOB+MODE)=mb|UNUSED_B_FIELDS;
    REG(GPIOC+MODE)=mc|UNUSED_C_FIELDS;
    /* Configure PB4 as EXTI4, falling edge, event-only (no ISR required). */
    REG(EXTI+0x84u)&=~WAKE_PINS;
    REG(EXTI+0x80u)&=~WAKE_PINS;
    REG(EXTI+0x64u)=(REG(EXTI+0x64u)&~3u)|1u;
    REG(EXTI+0x60u)=(REG(EXTI+0x60u)&~(3u<<8))|(1u<<8);
    REG(EXTI+0x00u)&=~WAKE_PINS;
    REG(EXTI+0x04u)|=WAKE_PIN;
    if(USB_ACTIVE_HIGH)REG(EXTI+0x00u)|=USB_PIN;else REG(EXTI+0x04u)|=USB_PIN;
    REG(EXTI+0x0Cu)=0x000600FFu; /* clear all documented configurable pending bits */
    /* Drain stale event before arming. Recheck level after arming to avoid
       missing a persistent ON edge at the sleep boundary. */
    __asm volatile("sev\n wfe" ::: "memory");
    REG(EXTI+0x84u)|=WAKE_PINS;
    REG(PWR)=(pwr&~(LPR_MASK|(3u<<12)|(1u<<19)))|LPR_ENABLE;
    if((REG(GPIOB+INPUT)&WAKE_PIN) && !usb_active(REG(GPIOB+INPUT)) && !(REG(0xE000EDF0u)&1u)){
        REG(SCB_SCR)=(scr&~((1u<<4)|(1u<<1)))|(1u<<2);
        __asm volatile("dsb\n wfe\n isb" ::: "memory");
    }
    REG(SCB_SCR)=scr&~(1u<<2);
    REG(EXTI+0x84u)&=~WAKE_PINS;
    REG(EXTI+0x04u)&=~WAKE_PINS;
    REG(EXTI+0x00u)&=~USB_PIN;
    REG(EXTI+0x0Cu)=WAKE_PINS;
    REG(PWR)=pwr;
    REG(RCC+0x3Cu)=apb;
    /* RM: HSI is selected automatically after STOP, 24 MHz calibration
       retained. Restore only our GPIO fields, then restart SysTick. */
    REG(GPIOA+MODE)=ma;
    REG(GPIOB+MODE)=mb;
    REG(GPIOC+MODE)=mc;
    REG(GPIOB+PULL)=pb;
    REG(SYST_CVR)=0;
    REG(SYST_CSR)=5u;
}
#endif
