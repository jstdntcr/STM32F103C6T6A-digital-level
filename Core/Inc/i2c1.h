#ifndef I2C1_H
#define I2C1_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

typedef enum
{
    I2C_INIT_NOT_STARTED,
    I2C_INIT_OK,
    I2C_INIT_LINES_LOW,
    I2C_INIT_SDA_NOT_LOW,
    I2C_INIT_SCL_NOT_LOW,
    I2C_INIT_SCL_NOT_HIGH,
    I2C_INIT_SDA_NOT_HIGH,
    I2C_INIT_BUSY
} I2cInitStatus;

typedef enum
{
    I2C_PROBE_IDLE,
    I2C_PROBE_ACK,
    I2C_PROBE_NACK,
    I2C_PROBE_TIMEOUT,
    I2C_PROBE_BUS_ERROR
} I2cProbeStatus;

/* Configure PB6/PB7 and I2C1 at 80 kHz. */
I2cInitStatus i2c1_init(void);

/* Reset the peripheral after an error and reconfigure its registers. */
void i2c1_reset(void);

/* Probe an address. last_sr1 points to a diagnostic variable. */
I2cProbeStatus i2c1_probe(uint8_t address, volatile uint32_t *last_sr1);

/* Transmit a byte sequence to a device with a 7-bit address. */
bool i2c1_write(uint8_t address, const uint8_t *data, size_t length);

/* Write the register address, issue a repeated START and read the data. */
bool i2c1_read_registers(uint8_t address, uint8_t reg, uint8_t *data, size_t length);

/* Last SR1 value on a transfer error (for debugging). */
extern volatile uint32_t i2c_transfer_error_sr1;

#endif
