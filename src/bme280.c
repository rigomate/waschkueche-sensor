#include "bme280.h"
#include "humidity.h"
#include "sam3n.h"
#include "board.h"
#include <stdbool.h>

/* BME280 registers (from datasheet) */
#define BME_REG_DIG_HP          0x88
#define BME_REG_PRESSURE        0xF3
#define BME_REG_TEMP            0xF5
#define BME_REG_HUMIDITY        0x76

/* SAM3N SMBUS peripheral addresses (SPI mode for SMBUS) */
/* SMBUS uses SPI peripheral with specific registers */
#define SMBUS_BASE    (SPI_BASE)          /* Use SPI peripheral for SMBUS operations */

/* SMBUS control/status register definitions within SPI peripheral */
#define SMCR_OFFSET   (SPI_BASE + 0x46c8u)     /* SMBus Control Register */
#define SPDR_OFFSET   (SPI_BASE + 0x4720u)     /* Single Data Register */

/* Access registers via base + offset */
/* SMBUS Base Register is at SPI_BASE + 0x46c0 for SAM3N */
#define SPCR          (*(volatile uint32_t *)(SMCR_OFFSET + 0x0))    /* Control register */
#define SMAR          (*(volatile uint32_t *)(SMCR_OFFSET + 0x1))   /* Address mask */
#define SBRR          (*(volatile uint8_t  *)(SMCR_OFFSET + 0x4))   /* Base register for speed config */
#define STSR          (*(volatile uint32_t *)(SMCR_OFFSET + 0x4))   /* Status register */

/* Single data register access - direct volatile pointer to SPI address */
#define SPDR_ADDR     (volatile uint8_t *)SPDR_OFFSET    /* Data register address */
#define SDR            *(volatile uint8_t *)SPDR_ADDR    /* Direct dereference of data register */

/* SMBUS control and status register bits (from SAM3N4C.svd) */
#define BME280_SMCR_MBEN     BIT(4)    /* Master enabled */
#define BME280_SMCR_SMBMOD   BIT(3)    /* SMBus mode */
#define SPSR_XFEE     BIT(7)    /* Xfer error */
#define SPSR_RBFE     BIT(6)    /* Read buffer full */
#define SPSR_RNF      BIT(5)    /* Read not finished */
#define SPSR_TBFE     BIT(4)    /* Transfer buffer full */
#define SPSR_TTF      BIT(3)    /* Transfer transmit full - WAIT COMPLETE FLAG */
#define SPSR_RXIE     BIT(2)    /* RX interrupt enabled */
#define SPSR_TXIE     BIT(1)    /* TX interrupt enabled */
#define SPSR_SB       BIT(0)    /* Start of block flag (after START/STOP) */

/* I2C SMBUS device address for BME280 */
#define SAMID_BME280   0x5E

/* I2C bus speed: 16 kHz (standard SMBus speed) */
#define BME280_SYS_CLOCK_HZ         48000000u  /* 48 MHz system clock for SAM3N */
#define BME280_SMBCLS               ((BME280_SYS_CLOCK_HZ / 16000.0f) - 2u)    /* Clock divider for 16kHz I2C */

/* PIO instance pointer (PIOA for PA pins) - use direct volatile dereference instead of struct access */
static volatile uint32_t *pio_dr = (volatile uint32_t *)0x400E1040u;  /* PIOA DR register at address 0x400E1000 + 0x40 */

/* GPIO bit masks for BME280 pins (PA3/PA4 from board.h) */
#define GPIO_BME_SDA    (1u << 3)   /* PA3 */
#define GPIO_BME_SCL    (1u << 4)   /* PA4 */

/* SMBUS configuration state */
static volatile bool i2c_initialized = false;

/**
 * Initialize the SMBUS peripheral for I2C communication
 */
static void smbus_init(void)
{
    /* Reset to default mode */
    *(volatile uint32_t *)&SPCR = 0;

    /* Configure master mode with I2C timing (SCBR for 16kHz = (48000000/1000.0f) - 2 */
    *(volatile uint32_t *)&SPCR |= BIT(4) | BIT(3);  /* Bits 4=MBEN, 3=SMBMOD */

    i2c_initialized = true;
}

/**
 * Initialize GPIO pins for BME280 communication
 */
static void bme_gpio_init(void)
{
    /* Configure PA3 (SDA) and PA4 (SCL) as PIO peripheral outputs initially HIGH */
    *pio_dr = 0;                        /* Clear all output drives first */
    volatile uint32_t *oddr = (volatile uint32_t *)0x400E1080u; /* PIOA ODDR register at address 0x400E1000 + 0x80 */
    *oddr = GPIO_BME_SDA | GPIO_BME_SCL; /* Set both pins HIGH */
}

/**
 * Initialize the BME280 sensor interface
 */
void bme280_init(void)
{
    bme_gpio_init();
    smbus_init();
}

/**
 * Poll SMBUS status to wait for completion
 */
static bool smbus_poll_complete(void)
{
    if (*(volatile uint32_t *)&STSR & SPSR_TTF) {
        return true;
    }

    /* Timeout protection - maximum 10ms */
    uint32_t timeout = 10000;


    while (timeout-- > 0 && !(*(volatile uint32_t *)&STSR & SPSR_TTF)) {
        delay_ms(1);
    }

    return false;
}

/**
 * Write data to BME280 via SMBUS master protocol
 * Uses START, DATA write, STOP sequence
 */
static bool smbus_write_data(uint8_t i2c_addr)
{
    /* 
     * SMBUS Master Protocol for I2C:
     * 1. Start condition on SDA line
     * 2. Write I2C device address with R/W bit set to 0 (write)
     * 3. Wait for transfer complete (SPSR_TTF)
     * 4. Read data back
     * 5. Stop condition
     */



    /* Check if already initialized */
    if (!i2c_initialized) {
        return false;
    }

    /* START condition - pull SDA low while SCL low */
    *(volatile uint32_t *)&SPCR |= (BME280_SMCR_MBEN | BME280_SMCR_SMBMOD);  /* Enable master mode, I2C timing */

    /* Wait for start bit (SPSR_SB) to be set, then clear it to generate START */
    while (!(*(volatile uint32_t *)&SPCR & SPSR_SB)) {
        delay_us(10);
    }

    *(volatile uint32_t *)&SPCR &= ~(SPSR_SB | BIT(4) | BIT(3));  /* Clear start bit and reset */

    /* Wait for start condition to complete (SPSR_TTF) */
    if (!smbus_poll_complete()) {
        return false;
    }

    /* Check for errors */
    if (*(volatile uint32_t *)&SPCR & SPSR_XFEE) {
        return false;
    }

    /* Write the I2C address with R/W=0 (write) */
    *((volatile uint8_t *)SPDR_ADDR) = i2c_addr << 1;

    /* Wait for transfer complete */
    if (!smbus_poll_complete()) {
        return false;
    }

    /* Check for errors again after write */
    if (*(volatile uint32_t *)&SPCR & SPSR_XFEE) {
        return false;
    }

    return true;
}

/**
 * Read data from BME280 via SMBUS master protocol
 * @param i2c_addr I2C address with R/W bit set (e.g., 0xBC for read)
 * @return Data register value (little-endian, up to 16 bits)
 */
uint16_t bme280_read(uint16_t reg_addr)
{
    /* BME280 device address: 0x5E */
    uint32_t i2c_addr = SAMID_BME280;

    /* I2C read mode requires R/W bit set to 1 */
    i2c_addr |= 1;

    if (!i2c_initialized) {
        return 0;
    }

    /* Check for error state (STOP condition not seen) */
    if (*(volatile uint32_t *)&SPCR & SPSR_XFEE || *(volatile uint32_t *)&STSR & SPSR_RBFE) {
        return 0;
    }

    /* START condition */
    *(volatile uint32_t *)&SPCR |= BME280_SMCR_MBEN | BME280_SMCR_SMBMOD;

    /* Wait for start bit to be ready, then generate it */
    while (!(*(volatile uint32_t *)&SPCR & SPSR_SB)) {
        delay_us(10);
    }

    *(volatile uint32_t *)&SPCR &= ~(SPSR_SB);  /* Clear SB to generate START */

    /* Wait for transfer complete after START */
    if (!smbus_poll_complete()) {
        return 0;
    }

    /* Write the I2C address with R/W=1 (read) */
    *((volatile uint8_t *)SPDR_ADDR) = i2c_addr;

    /* Wait for write to complete */
    if (!smbus_poll_complete()) {
        return 0;
    }

    /* Check for errors after address write */
    if (*(volatile uint32_t *)&SPCR & SPSR_XFEE || *(volatile uint32_t *)&STSR & SPSR_RBFE) {
        return 0;
    }

    /* Wait to receive data from BME280 */
    while (!(*(volatile uint32_t *)&STSR & SPSR_TTF)) {
        delay_us(1);
    }

    /* Read the first byte (little-endian) */
    uint32_t value = *((volatile uint8_t *)SPDR_ADDR);

    /* Wait for second byte transfer to complete */
    *(volatile uint8_t *)SPDR_ADDR = (*(volatile uint8_t *)(SPDR_ADDR + 1)) | ((*(volatile uint8_t *)SPDR_ADDR) << 8);  /* LSB first, then MSB */

    return value;
}

/**
 * Perform raw SMBUS master protocol operation for BME280
 * @param reg_addr Register address in BME280
 * @return Read register value as 16-bit data
 */
uint16_t bme280_read_reg(uint16_t reg_addr)
{
    /* I2C read address with R/W bit set */
    uint32_t i2c_address = (SAMID_BME280 << 1) | 1;

    if (!i2c_initialized) {
        return 0;
    }

    /* Check initial error state */
    if (*(volatile uint32_t *)&SPCR & SPSR_XFEE || *(volatile uint32_t *)&STSR & SPSR_RBFE) {
        return 0;
    }

    /* Configure master mode for I2C */
    *(volatile uint32_t *)&SPCR |= BIT(4) | BIT(3);  /* MBEN bit 4, SMBMOD bit 3 */

    /* Generate START condition */
    while (!(*(volatile uint32_t *)&SPCR & SPSR_SB)) {
        delay_us(10);
    }
    *(volatile uint32_t *)&SPCR &= ~(SPSR_SB | BIT(4) | BIT(3));  /* Clear to generate START */

    /* Wait for START completion */
    if (!smbus_poll_complete()) {
        return 0;
    }

    /* Write I2C address with read bit (R/W=1) */
    *(volatile uint8_t *)SPDR_ADDR = i2c_address;

    if (!smbus_poll_complete()) {
        return 0;
    }

    if (*(volatile uint32_t *)&SPCR & SPSR_XFEE || *(volatile uint32_t *)&STSR & SPSR_RBFE) {
        return 0;
    }

    /* Receive first byte of data from BME280 */
    while (!(*(volatile uint32_t *)&STSR & SPSR_TTF)) {
        delay_us(1);
    }

    uint32_t value = *((volatile uint8_t *)SPDR_ADDR);

    if (!smbus_poll_complete()) {
        return 0;
    }

    /* Receive second byte */
    while (!(*(volatile uint32_t *)&STSR & SPSR_TTF)) {
        delay_us(1);
    }

    *((volatile uint8_t *)SPDR_ADDR) |= ((*(volatile uint8_t *)(SPDR_ADDR + 1)) | ((*(volatile uint8_t *)SPDR_ADDR) << 8));

    if (!smbus_poll_complete()) {
        return 0;
    }

    /* Check for errors */
    if (*(volatile uint32_t *)&SPCR & SPSR_XFEE || *(volatile uint32_t *)&STSR & SPSR_RBFE) {
        return 0;
    }

    /* Generate STOP condition and wait */
    *(volatile uint32_t *)&SPCR &= ~(BME280_SMCR_MBEN | BME280_SMCR_SMBMOD);

    while (!(*(volatile uint32_t *)&STSR & SPSR_TTF)) {
        delay_us(1);
    }

    return value;
}
