#include "sam3n.h"

extern uint32_t _sdata, _edata, _etext, _sbss, _ebss, _estack;
int main(void);

void Reset_Handler(void);
void Dummy_Handler(void);

void NMI_Handler(void)        __attribute__((weak, alias("Dummy_Handler")));
void HardFault_Handler(void)  __attribute__((weak, alias("Dummy_Handler")));
void MemManage_Handler(void)  __attribute__((weak, alias("Dummy_Handler")));
void BusFault_Handler(void)   __attribute__((weak, alias("Dummy_Handler")));
void UsageFault_Handler(void) __attribute__((weak, alias("Dummy_Handler")));
void SVC_Handler(void)        __attribute__((weak, alias("Dummy_Handler")));
void DebugMon_Handler(void)   __attribute__((weak, alias("Dummy_Handler")));
void PendSV_Handler(void)     __attribute__((weak, alias("Dummy_Handler")));
void SysTick_Handler(void)    __attribute__((weak, alias("Dummy_Handler")));
void SUPC_Handler(void)       __attribute__((weak, alias("Dummy_Handler")));
void RSTC_Handler(void)       __attribute__((weak, alias("Dummy_Handler")));
void RTC_Handler(void)        __attribute__((weak, alias("Dummy_Handler")));
void RTT_Handler(void)        __attribute__((weak, alias("Dummy_Handler")));
void WDT_Handler(void)        __attribute__((weak, alias("Dummy_Handler")));
void PMC_Handler(void)        __attribute__((weak, alias("Dummy_Handler")));
void EFC_Handler(void)        __attribute__((weak, alias("Dummy_Handler")));
void UART0_Handler(void)      __attribute__((weak, alias("Dummy_Handler")));
void UART1_Handler(void)      __attribute__((weak, alias("Dummy_Handler")));
void PIOA_Handler(void)       __attribute__((weak, alias("Dummy_Handler")));
void PIOB_Handler(void)       __attribute__((weak, alias("Dummy_Handler")));
void PIOC_Handler(void)       __attribute__((weak, alias("Dummy_Handler")));
void USART0_Handler(void)     __attribute__((weak, alias("Dummy_Handler")));
void USART1_Handler(void)     __attribute__((weak, alias("Dummy_Handler")));
void TWI0_Handler(void)       __attribute__((weak, alias("Dummy_Handler")));
void TWI1_Handler(void)       __attribute__((weak, alias("Dummy_Handler")));
void SPI_Handler(void)        __attribute__((weak, alias("Dummy_Handler")));
void TC0_Handler(void)        __attribute__((weak, alias("Dummy_Handler")));
void TC1_Handler(void)        __attribute__((weak, alias("Dummy_Handler")));
void TC2_Handler(void)        __attribute__((weak, alias("Dummy_Handler")));
void TC3_Handler(void)        __attribute__((weak, alias("Dummy_Handler")));
void TC4_Handler(void)        __attribute__((weak, alias("Dummy_Handler")));
void TC5_Handler(void)        __attribute__((weak, alias("Dummy_Handler")));
void ADC_Handler(void)        __attribute__((weak, alias("Dummy_Handler")));
void DACC_Handler(void)       __attribute__((weak, alias("Dummy_Handler")));
void PWM_Handler(void)        __attribute__((weak, alias("Dummy_Handler")));

__attribute__((section(".vectors"), used))
void (*const g_pfnVectors[])(void) = {
    (void (*)(void))(&_estack),
    Reset_Handler,
    NMI_Handler,
    HardFault_Handler,
    MemManage_Handler,
    BusFault_Handler,
    UsageFault_Handler,
    0, 0, 0, 0,
    SVC_Handler,
    DebugMon_Handler,
    0,
    PendSV_Handler,
    SysTick_Handler,
    SUPC_Handler,
    RSTC_Handler,
    RTC_Handler,
    RTT_Handler,
    WDT_Handler,
    PMC_Handler,
    EFC_Handler,
    0,
    UART0_Handler,
    UART1_Handler,
    0,
    PIOA_Handler,
    PIOB_Handler,
    PIOC_Handler,
    USART0_Handler,
    USART1_Handler,
    0, 0, 0,
    TWI0_Handler,
    TWI1_Handler,
    SPI_Handler,
    0,
    TC0_Handler,
    TC1_Handler,
    TC2_Handler,
    TC3_Handler,
    TC4_Handler,
    TC5_Handler,
    ADC_Handler,
    DACC_Handler,
    PWM_Handler,
};

void Dummy_Handler(void)
{
    while (1) {
    }
}

void Reset_Handler(void)
{
    uint32_t *src = &_etext;
    uint32_t *dst = &_sdata;

    while (dst < &_edata) {
        *dst++ = *src++;
    }

    dst = &_sbss;
    while (dst < &_ebss) {
        *dst++ = 0;
    }

    SCB_VTOR = IFLASH_ADDR;
    main();

    while (1) {
    }
}
