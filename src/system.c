#include "system.h"
#include "board.h"

#define SYST_CSR_ENABLE   BIT(0)
#define SYST_CSR_TICKINT  BIT(1)
#define SYST_CSR_CLKSOURCE BIT(2)

static volatile uint32_t system_tick_ms;

void delay_us(uint32_t us);
void delay_ms(uint32_t ms);

void SysTick_Handler(void)
{
    system_tick_ms++;
}

uint32_t system_millis(void)
{
    return system_tick_ms;
}

static void wait_pmc(uint32_t mask)
{
    while ((PMC->SR & mask) != mask) {
    }
}

void system_init(void)
{
    /* Watchdog is write-once; disable it for this demo. */
    WDT->MR = WDT_MR_WDDIS;
    delay_ms(1);

    /* 2 wait states for 48 MHz flash access. */
    EFC->FMR = EEFC_FMR_FWS(2);
    delay_ms(1);

    /* Enable the 12 MHz crystal, then select it as MAINCK. */
    PMC->CKGR_MOR = CKGR_MOR_KEY | CKGR_MOR_MOSCXTEN | CKGR_MOR_MOSCXTST(8) | CKGR_MOR_MOSCRCEN;
    wait_pmc(PMC_SR_MOSCXTS);
    delay_ms(1);

    PMC->CKGR_MOR = CKGR_MOR_KEY | CKGR_MOR_MOSCXTEN | CKGR_MOR_MOSCXTST(8) |
                    CKGR_MOR_MOSCRCEN | CKGR_MOR_MOSCSEL;
    wait_pmc(PMC_SR_MOSCSELS);
    delay_ms(1);

    PMC->MCKR = (PMC->MCKR & ~0x3u) | PMC_MCKR_CSS_MAIN;
    wait_pmc(PMC_SR_MCKRDY);
    delay_ms(1);

    /* PLLA = 12 MHz * (3+1) / 1 = 48 MHz. */
    PMC->CKGR_PLLAR = CKGR_PLLAR_ONE | CKGR_PLLAR_MULA(3) | CKGR_PLLAR_DIVA(1) |
                      CKGR_PLLAR_PLLACOUNT(0x3F);
    wait_pmc(PMC_SR_LOCKA);
    delay_ms(1);

    PMC->MCKR = PMC_MCKR_CSS_MAIN | PMC_MCKR_PRES_1;
    wait_pmc(PMC_SR_MCKRDY);
    delay_ms(1);

    PMC->MCKR = PMC_MCKR_CSS_PLLA | PMC_MCKR_PRES_1;
    wait_pmc(PMC_SR_MCKRDY);
    delay_ms(1);

    PMC->PCER0 = BIT(ID_PIOA) | BIT(ID_PIOB) | BIT(ID_PIOC) | BIT(ID_SPI) | BIT(ID_TWI0);
    delay_ms(1);

    system_tick_ms = 0u;
    SYST_RVR = 48000u - 1u;
    SYST_CVR = 0u;
    SYST_CSR = SYST_CSR_ENABLE | SYST_CSR_TICKINT | SYST_CSR_CLKSOURCE;
}

void delay_us(uint32_t us)
{
    /* ~48 cycles per microsecond at 48 MHz; inner loop is a few cycles. */
    volatile uint32_t count = us * 8u;
    while (count--) {
    }
}

void delay_ms(uint32_t ms)
{
    while (ms--) {
        delay_us(1000);
    }
}
