#include "main.h"
#include "i2c1.h"
#include <stdbool.h>

/* 80 kHz: repeated START limitation in ES0348, section 2.8.5. */
#define I2C_CLOCK_HZ        80000u
#define I2C_TIMEOUT_MS         5u
#define I2C_RECOVERY_STEP_MS   2u

/* PB6 = SCL, PB7 = SDA. Each pin has four bits in CRL. */
#define I2C_PIN_CONFIG_MASK (GPIO_CRL_MODE6 | GPIO_CRL_CNF6 | \
                             GPIO_CRL_MODE7 | GPIO_CRL_CNF7)
#define I2C_PINS (GPIO_IDR_IDR6 | GPIO_IDR_IDR7)
#define I2C_ERRORS (I2C_SR1_BERR | I2C_SR1_ARLO | I2C_SR1_OVR | I2C_SR1_TIMEOUT)

static void i2c_pins_init(void)
{
    /* MODE = 10 (2 MHz), CNF = 11 (alternate function, open-drain).
       In open-drain mode, pull-up resistors establish the high level. */
    GPIOB->CRL = (GPIOB->CRL & ~I2C_PIN_CONFIG_MASK) |
                 GPIO_CRL_MODE6_1 | GPIO_CRL_CNF6 |
                 GPIO_CRL_MODE7_1 | GPIO_CRL_CNF7;
}

void i2c1_reset(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;
    (void)RCC->APB1ENR;

    /* Disable I2C before resetting and configuring it. */
    I2C1->CR1 = 0u;

    /* SWRST resets the I2C state before configuration. */
    I2C1->CR1 = I2C_CR1_SWRST;
    (void)I2C1->CR1;
    I2C1->CR1 = 0u;

    /* FREQ is the APB1 frequency in MHz (8).
       CCR is the number of clock cycles per SCL half-period (50 at 80 kHz).
       TRISE is the maximum rise time in clock cycles plus one (9). */
    I2C1->CR2 = CPU_CLOCK_HZ / 1000000u;
    I2C1->CCR = CPU_CLOCK_HZ / (2u * I2C_CLOCK_HZ);
    I2C1->TRISE = CPU_CLOCK_HZ / 1000000u + 1u;

    /* OAR1 bit 14 must be set to 1 (required by RM0008). */
    I2C1->OAR1 = 1u << 14;
    I2C1->CR1 = I2C_CR1_PE;
}

/* Wait for the specified pin level with a timeout in case of disconnection. */
static bool wait_pin_level(uint32_t pins, uint32_t level)
{
    const uint32_t start = milliseconds;
    while ((GPIOB->IDR & pins) != level)
    {
        if (milliseconds - start >= I2C_TIMEOUT_MS)
        {
            return false;
        }
    }
    return true;
}

/* Toggle the lines in the sequence specified in ES0348, section 2.8.7.
   Allow the signal level to settle after each change. */
static I2cInitStatus i2c_toggle_lines(void)
{
    GPIOB->BSRR = GPIO_BSRR_BR7;  /* SDA = 0 */
    delay_ms(I2C_RECOVERY_STEP_MS);
    if (!wait_pin_level(GPIO_IDR_IDR7, 0u))
    {
        return I2C_INIT_SDA_NOT_LOW;
    }

    GPIOB->BSRR = GPIO_BSRR_BR6;  /* SCL = 0 */
    delay_ms(I2C_RECOVERY_STEP_MS);
    if (!wait_pin_level(GPIO_IDR_IDR6, 0u))
    {
        return I2C_INIT_SCL_NOT_LOW;
    }

    GPIOB->BSRR = GPIO_BSRR_BS6;  /* SCL = 1 */
    delay_ms(I2C_RECOVERY_STEP_MS);
    if (!wait_pin_level(GPIO_IDR_IDR6, GPIO_IDR_IDR6))
    {
        return I2C_INIT_SCL_NOT_HIGH;
    }

    GPIOB->BSRR = GPIO_BSRR_BS7;  /* SDA = 1 (STOP) */
    delay_ms(I2C_RECOVERY_STEP_MS);
    if (!wait_pin_level(GPIO_IDR_IDR7, GPIO_IDR_IDR7))
    {
        return I2C_INIT_SDA_NOT_HIGH;
    }
    return I2C_INIT_OK;
}

/* STM32F103x6: BUSY can remain set even when the bus is idle.
   Run the recovery procedure at every startup before enabling I2C. */
static I2cInitStatus i2c_prepare_bus(void)
{
    I2C1->CR1 = 0u;

    /* General-purpose open-drain outputs (CNF = 01), both lines initially released. */
    GPIOB->BSRR = GPIO_BSRR_BS6 | GPIO_BSRR_BS7;
    GPIOB->CRL = (GPIOB->CRL & ~I2C_PIN_CONFIG_MASK) |
                 GPIO_CRL_MODE6_1 | GPIO_CRL_CNF6_0 |
                 GPIO_CRL_MODE7_1 | GPIO_CRL_CNF7_0;
    delay_ms(I2C_RECOVERY_STEP_MS);

    I2cInitStatus status = I2C_INIT_LINES_LOW;
    if (wait_pin_level(I2C_PINS, I2C_PINS))
    {
        status = i2c_toggle_lines();
    }

    /* Release the lines and restore I2C mode even on error. */
    GPIOB->BSRR = GPIO_BSRR_BS6 | GPIO_BSRR_BS7;
    i2c_pins_init();
    i2c1_reset();
    return status;
}

static bool wait_bus_free(void)
{
    const uint32_t start = milliseconds;
    while ((I2C1->SR2 & I2C_SR2_BUSY) != 0u ||
           (I2C1->CR1 & I2C_CR1_STOP) != 0u)
    {
        if (milliseconds - start >= I2C_TIMEOUT_MS)
        {
            return false;
        }
    }
    return true;
}

/* Wait for an SR1 event, an error or a timeout. */
static uint32_t wait_sr1(uint32_t flags, volatile uint32_t *last_sr1)
{
    const uint32_t start = milliseconds;
    uint32_t status;
    do
    {
        status = I2C1->SR1;
        if ((status & (flags | I2C_ERRORS)) != 0u)
        {
            break;
        }
    } while (milliseconds - start < I2C_TIMEOUT_MS);

    if (last_sr1 != NULL)
    {
        *last_sr1 = status;
    }
    return status;
}

I2cProbeStatus i2c1_probe(uint8_t address, volatile uint32_t *last_sr1)
{
    if (!wait_bus_free())
    {
        *last_sr1 = I2C1->SR1;
        return I2C_PROBE_TIMEOUT;
    }

    /* 1. START begins the transfer. Hardware sets SB. */
    I2C1->CR1 |= I2C_CR1_START;
    uint32_t status = wait_sr1(I2C_SR1_SB, last_sr1);
    if ((status & I2C_ERRORS) != 0u)
    {
        return I2C_PROBE_BUS_ERROR;
    }
    if ((status & I2C_SR1_SB) == 0u)
    {
        return I2C_PROBE_TIMEOUT;
    }

    /* 2. Send the 7-bit address. The least significant R/W bit is 0 (write). */
    I2C1->DR = (uint32_t)address << 1u;

    /* 3. ADDR indicates ACK (the device responded), AF indicates NACK. */
    status = wait_sr1(I2C_SR1_ADDR | I2C_SR1_AF, last_sr1);
    if ((status & I2C_ERRORS) != 0u)
    {
        return I2C_PROBE_BUS_ERROR;
    }

    I2cProbeStatus result;
    if ((status & I2C_SR1_ADDR) != 0u)
    {
        /* Reading SR1 followed by SR2 clears ADDR and releases SCL. */
        (void)I2C1->SR1;
        (void)I2C1->SR2;
        result = I2C_PROBE_ACK;
    }
    else if ((status & I2C_SR1_AF) != 0u)
    {
        result = I2C_PROBE_NACK;
    }
    else
    {
        return I2C_PROBE_TIMEOUT;
    }

    /* 4. STOP ends the transfer. No data is written to the device. */
    I2C1->CR1 |= I2C_CR1_STOP;
    if (result == I2C_PROBE_NACK)
    {
        /* Clear AF by writing zero to the flag. */
        I2C1->SR1 &= ~I2C_SR1_AF;
    }
    if (!wait_bus_free())
    {
        return I2C_PROBE_TIMEOUT;
    }
    return result;
}

I2cInitStatus i2c1_init(void)
{
    /* Enable the GPIOB, AFIO and I2C1 clocks. */
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN | RCC_APB2ENR_AFIOEN;
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;
    (void)RCC->APB1ENR;

    /* I2C1: default PB6/PB7 pins. Keep the SWD debugger available. */
    AFIO->MAPR = AFIO_MAPR_SWJ_CFG_JTAGDISABLE;

    const I2cInitStatus status = i2c_prepare_bus();
    if (status != I2C_INIT_OK)
    {
        return status;
    }

    if (!wait_bus_free())
    {
        return I2C_INIT_BUSY;
    }
    return I2C_INIT_OK;
}

volatile uint32_t i2c_transfer_error_sr1;

/* NACK (AF) is also an error during normal transfers. */
static bool wait_event(uint32_t flag)
{
    const uint32_t status = wait_sr1(flag | I2C_SR1_AF, NULL);
    return (status & flag) != 0u && (status & (I2C_ERRORS | I2C_SR1_AF)) == 0u;
}

static void clear_address_flag(void)
{
    (void)I2C1->SR1;
    (void)I2C1->SR2;
}

/* Issue START, then send the device address with the R/W bit. Leave ADDR set. */
static bool send_address(uint8_t address, bool read)
{
    I2C1->CR1 |= I2C_CR1_START;
    if (!wait_event(I2C_SR1_SB))
    {
        return false;
    }
    I2C1->DR = ((uint32_t)address << 1u) | (read ? 1u : 0u);
    return wait_event(I2C_SR1_ADDR);
}

static bool transfer_failed(void)
{
    i2c_transfer_error_sr1 = I2C1->SR1;
    if ((I2C1->SR2 & I2C_SR2_MSL) != 0u)
    {
        I2C1->CR1 |= I2C_CR1_STOP;
        I2C1->SR1 &= ~I2C_SR1_AF;
        wait_bus_free();
    }
    i2c1_reset();
    return false;
}

bool i2c1_write(uint8_t address, const uint8_t *data, size_t length)
{
    if (length == 0u || data == NULL || address > 0x7Fu)
    {
        return false;
    }
    if (!wait_bus_free() || !send_address(address, false))
    {
        return transfer_failed();
    }
    clear_address_flag();

    /* TXE indicates that DR is ready for the next byte. */
    for (size_t i = 0u; i < length; ++i)
    {
        if (!wait_event(I2C_SR1_TXE))
        {
            return transfer_failed();
        }
        I2C1->DR = data[i];
    }

    /* BTF confirms that transmission of the last byte is complete. */
    if (!wait_event(I2C_SR1_BTF))
    {
        return transfer_failed();
    }
    I2C1->CR1 |= I2C_CR1_STOP;
    if (!wait_bus_free())
    {
        return transfer_failed();
    }
    return true;
}

/* When interrupts are disabled, SysTick cannot update milliseconds.
   Limit the number of iterations when waiting for BTF in the critical section. */
static bool wait_btf_critical(void)
{
    for (uint32_t count = 0u; count < CPU_CLOCK_HZ / 1000u * I2C_TIMEOUT_MS; ++count)
    {
        const uint32_t status = I2C1->SR1;
        if ((status & (I2C_ERRORS | I2C_SR1_AF)) != 0u)
        {
            return false;
        }
        if ((status & I2C_SR1_BTF) != 0u)
        {
            return true;
        }
    }
    return false;
}

/* Receive the final bytes using the STM32F1-specific procedure (RM0008). */
static bool receive_bytes(uint8_t *data, size_t length)
{
    if (length == 1u)
    {
        I2C1->CR1 &= ~I2C_CR1_ACK;  /* Last byte: NACK. */
        const uint32_t primask = __get_PRIMASK();
        __disable_irq();
        clear_address_flag();
        I2C1->CR1 |= I2C_CR1_STOP;
        __set_PRIMASK(primask);

        if (!wait_event(I2C_SR1_RXNE))
        {
            return false;
        }
        data[0] = (uint8_t)I2C1->DR;
        return true;
    }

    if (length == 2u)
    {
        I2C1->CR1 |= I2C_CR1_POS;
        const uint32_t primask = __get_PRIMASK();
        __disable_irq();
        clear_address_flag();
        I2C1->CR1 &= ~I2C_CR1_ACK;
        __set_PRIMASK(primask);
    }
    else
    {
        clear_address_flag();

        /* Read with ACK while more than three bytes remain. */
        while (length > 3u)
        {
            if (!wait_event(I2C_SR1_RXNE))
            {
                return false;
            }
            *data++ = (uint8_t)I2C1->DR;
            --length;
        }
    }

    if (!wait_event(I2C_SR1_BTF))
    {
        return false;
    }

    /* Prevent interrupts from delaying the ACK/STOP/DR sequence. */
    const uint32_t primask = __get_PRIMASK();
    __disable_irq();
    if (length == 3u)
    {
        I2C1->CR1 &= ~I2C_CR1_ACK;
        *data++ = (uint8_t)I2C1->DR;
        if (!wait_btf_critical())
        {
            __set_PRIMASK(primask);
            return false;
        }
    }
    I2C1->CR1 |= I2C_CR1_STOP;
    data[0] = (uint8_t)I2C1->DR;
    data[1] = (uint8_t)I2C1->DR;
    __set_PRIMASK(primask);
    return true;
}

bool i2c1_read_registers(uint8_t address, uint8_t reg, uint8_t *data, size_t length)
{
    if (length == 0u || data == NULL || address > 0x7Fu)
    {
        return false;
    }
    if (!wait_bus_free() || !send_address(address, false))
    {
        return transfer_failed();
    }
    clear_address_flag();
    if (!wait_event(I2C_SR1_TXE))
    {
        return transfer_failed();
    }
    I2C1->DR = reg;
    if (!wait_event(I2C_SR1_BTF))
    {
        return transfer_failed();
    }

    /* Repeated START: select the same device for reading. */
    I2C1->CR1 &= ~I2C_CR1_POS;
    I2C1->CR1 |= I2C_CR1_ACK;
    if (!send_address(address, true) || !receive_bytes(data, length))
    {
        return transfer_failed();
    }
    /* Wait for hardware to clear STOP before the next write to CR1. */
    if (!wait_bus_free())
    {
        return transfer_failed();
    }
    I2C1->CR1 &= ~(I2C_CR1_ACK | I2C_CR1_POS);
    return true;
}
