#ifndef ADC_H
#define ADC_H
#define ADC_DIAG ((volatile uint32_t *)0x20000400u)
#define ADC_DIAG_WORDS 32u
#define ADC_DIAG_MAGIC 0x52313441u
extern unsigned author_adc_raw(void);
static unsigned read_battery_mv(void) {
    for(unsigned i=0;i<ADC_DIAG_WORDS;i++) ADC_DIAG[i]=0;
    ADC_DIAG[0]=ADC_DIAG_MAGIC;
    ADC_DIAG[7]=REG(GPIOB+INPUT);
    ADC_DIAG[10]=REG(0x1fff0020u);
    unsigned raw=author_adc_raw();
    unsigned mv=battery_mv(raw);
    ADC_DIAG[3]=mv;
    if(mv)ADC_DIAG[1]=5;
    return mv;
}
#endif
