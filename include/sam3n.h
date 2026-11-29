#ifndef SAM3N_H
#define SAM3N_H

#include <stdint.h>

#define __IO  volatile
#define __O   volatile
#define __I   volatile const

#define BIT(n) (1u << (n))

/* Memory */
#define IFLASH_ADDR  0x00400000u
#define IRAM_ADDR    0x20000000u

/* SPI Base Address (used for SMBUS controller) */
#define SPI_BASE     0x40008000u

/* SAM3N4C specific: SMBUS Controller within SPI peripheral */
/* SMBUS registers are located at SPI_BASE + offset */
#define SMCR_OFFSET   (SPI_BASE + 0x46c8u)    /* SMBus Control Register */
#define SPDR_OFFSET   (SPI_BASE + 0x4720u)    /* Single Data Register */

/* SMBUS Control and Status Registers bits */
#define SPCR_SMCR     BIT(13)                   /* SMBus Control register within SPI */
#define SPCR_SMAR     BIT(13)                   /* Address mask register offset */
#define SPCR_SBRR     (0x4u << 16)              /* Shift speed base at offset 0x46c8+0x4 */
#define SPCR_STSR     (0x4u << 16)              /* Status register at offset 0x46c8+0x4 */

/* Peripheral IDs */
#define ID_SUPC   0
#define ID_RSTC   1
#define ID_RTC    2
#define ID_RTT    3
#define ID_WDT    4
#define ID_PMC    5
#define ID_EFC    6
#define ID_UART0  8
#define ID_UART1  9
#define ID_PIOA   11
#define ID_PIOB   12
#define ID_PIOC   13
#define ID_USART0 14
#define ID_USART1 15
#define ID_TWI0 19
#define ID_SPI    21

/* Cortex-M3 */
#define SCB_VTOR   (*(volatile uint32_t *)0xE000ED08u)
#define SCB_AIRCR  (*(volatile uint32_t *)0xE000ED0Cu)
#define SYST_CSR   (*(volatile uint32_t *)0xE000E010u)
#define SYST_RVR   (*(volatile uint32_t *)0xE000E014u)
#define SYST_CVR   (*(volatile uint32_t *)0xE000E018u)
#define NVIC_ISER0 (*(volatile uint32_t *)0xE000E100u)

typedef struct {
    __O  uint32_t PER;
    __O  uint32_t PDR;
    __I  uint32_t PSR;
    uint32_t reserved0;
    __O  uint32_t OER;
    __O  uint32_t ODR;
    __I  uint32_t OSR;
    uint32_t reserved1;
    __O  uint32_t IFER;
    __O  uint32_t IFDR;
    __I  uint32_t IFSR;
    uint32_t reserved2;
    __O  uint32_t SODR;
    __O  uint32_t CODR;
    __I  uint32_t ODSR;
    __I  uint32_t PDSR;
    __O  uint32_t IER;
    __O  uint32_t IDR;
    __I  uint32_t IMR;
    __I  uint32_t ISR;
    __O  uint32_t MDER;
    __O  uint32_t MDDR;
    __I  uint32_t MDSR;
    uint32_t reserved3;
    __O  uint32_t PUDR;
    __O  uint32_t PUER;
    __I  uint32_t PUSR;
    uint32_t reserved4;
    __IO uint32_t ABSR;
    uint32_t reserved5[3];
    __O  uint32_t SCIFSR;
    __O  uint32_t DIFSR;
    __I  uint32_t IFDGSR;
    __IO uint32_t SCDR;
    __O  uint32_t OWER;
    __O  uint32_t OWDR;
    __I  uint32_t OWSR;
} Pio;

#define PIOA ((Pio *)0x400E0E00u)
#define PIOB ((Pio *)0x400E1000u)
#define PIOC ((Pio *)0x400E1200u)

typedef struct {
    __O  uint32_t CR;
    __IO uint32_t MR;
    __I  uint32_t RDR;
    __O  uint32_t TDR;
    __I  uint32_t SR;
    __O  uint32_t IER;
    __O  uint32_t IDR;
    __I  uint32_t IMR;
    uint32_t reserved0[4];  // 0x20–0x2C
    __IO uint32_t CSR[4];   // 0x30–0x3C
} Spi;

#define SPI ((Spi *)0x40008000u)

#define SPI_CR_SPIEN     BIT(0)
#define SPI_CR_SPIDIS    BIT(1)
#define SPI_CR_SWRST     BIT(7)
#define SPI_CR_LASTXFER  BIT(24)

#define SPI_MR_MSTR      BIT(0)
#define SPI_MR_PS        BIT(1)
#define SPI_MR_PCSDEC    BIT(2)
#define SPI_MR_MODFDIS   BIT(4)
#define SPI_MR_WDRBT     BIT(5)
#define SPI_MR_LLB       BIT(7)
#define SPI_MR_PCS(v)    ((uint32_t)(v) << 16)

#define SPI_SR_RDRF      BIT(0)
#define SPI_SR_TDRE      BIT(1)
#define SPI_SR_TXEMPTY   BIT(9)

#define SPI_CSR_CPOL     BIT(0)
#define SPI_CSR_NCPHA    BIT(1)
#define SPI_CSR_CSAAT    BIT(3)
#define SPI_CSR_BITS_8   (0u << 4)
#define SPI_CSR_BITS_16  (8u << 4)
#define SPI_CSR_SCBR(v)  ((uint32_t)(v) << 8)
#define SPI_CSR_DLYBS(v) ((uint32_t)(v) << 16)
#define SPI_CSR_DLYBCT(v) ((uint32_t)(v) << 24)

/* NPCS2 asserted when PCS = 0b1011 */
#define SPI_PCS_NPCS2    0xBu

typedef struct {
    __O  uint32_t CR;
    __IO uint32_t MMR;
    __IO uint32_t SMR;
    __IO uint32_t IADR;
    __IO uint32_t CWGR;
    uint32_t reserved0[3];
    __I  uint32_t SR;
    __O  uint32_t IER;
    __O  uint32_t IDR;
    __I  uint32_t IMR;
    __I  uint32_t RHR;
    __O  uint32_t THR;
} Twi;

#define TWI0 ((Twi *)0x40018000u)

#define TWI_CR_START   BIT(0)
#define TWI_CR_STOP    BIT(1)
#define TWI_CR_MSEN    BIT(2)
#define TWI_CR_MSDIS   BIT(3)
#define TWI_CR_SWRST   BIT(7)

#define TWI_MMR_IADRSZ_1_BYTE BIT(8)
#define TWI_MMR_MREAD         BIT(12)
#define TWI_MMR_DADR(v)       ((uint32_t)(v) << 16)

#define TWI_SR_TXCOMP  BIT(0)
#define TWI_SR_RXRDY   BIT(1)
#define TWI_SR_TXRDY   BIT(2)
#define TWI_SR_OVRE    BIT(6)
#define TWI_SR_NACK    BIT(8)
#define TWI_SR_ARBLST  BIT(9)

typedef struct {
    __O  uint32_t SCER;
    __O  uint32_t SCDR;
    __I  uint32_t SCSR;
    uint32_t reserved0;
    __O  uint32_t PCER0;
    __O  uint32_t PCDR0;
    __I  uint32_t PCSR0;
    uint32_t reserved1;
    __IO uint32_t CKGR_MOR;
    __IO uint32_t CKGR_MCFR;
    __IO uint32_t CKGR_PLLAR;
    uint32_t reserved2;
    __IO uint32_t MCKR;
    uint32_t reserved3[3];
    __IO uint32_t PCK[3];
    uint32_t reserved4[5];
    __O  uint32_t IER;
    __O  uint32_t IDR;
    __I  uint32_t SR;
    __I  uint32_t IMR;
} Pmc;

#define PMC ((Pmc *)0x400E0400u)

#define CKGR_MOR_MOSCXTEN   BIT(0)
#define CKGR_MOR_MOSCRCEN   BIT(3)
#define CKGR_MOR_MOSCXTST(v) ((uint32_t)(v) << 8)
#define CKGR_MOR_KEY        (0x37u << 16)
#define CKGR_MOR_MOSCSEL    BIT(24)

#define CKGR_PLLAR_DIVA(v)    ((uint32_t)(v) << 0)
#define CKGR_PLLAR_PLLACOUNT(v) ((uint32_t)(v) << 8)
#define CKGR_PLLAR_MULA(v)    ((uint32_t)(v) << 16)
#define CKGR_PLLAR_ONE        BIT(29)

#define PMC_MCKR_CSS_SLOW  0u
#define PMC_MCKR_CSS_MAIN  1u
#define PMC_MCKR_CSS_PLLA  2u
#define PMC_MCKR_PRES_1    (0u << 4)

#define PMC_SR_MOSCXTS  BIT(0)
#define PMC_SR_LOCKA    BIT(1)
#define PMC_SR_MCKRDY   BIT(3)
#define PMC_SR_MOSCSELS BIT(16)
#define PMC_SR_MOSCRCS  BIT(17)

typedef struct {
    __IO uint32_t FMR;
    __O  uint32_t FCR;
    __I  uint32_t FSR;
    __I  uint32_t FRR;
} Efc;

#define EFC ((Efc *)0x400E0A00u)
#define EEFC_FMR_FWS(v) ((uint32_t)(v) << 8)

typedef struct {
    __O  uint32_t CR;
    __IO uint32_t MR;
    __I  uint32_t SR;
} Wdt;

#define WDT ((Wdt *)0x400E1450u)
#define WDT_MR_WDDIS BIT(15)

#define SYSTEM_CLOCK_HZ 48000000u
#define OSC_HZ          12000000u

#endif
