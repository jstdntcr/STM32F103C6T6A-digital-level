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

/* Настройка PB6/PB7 и I2C1 на 80 кГц. */
I2cInitStatus i2c1_init(void);

/* Сброс периферии после ошибки и повторная настройка её регистров. */
void i2c1_reset(void);

/* Проверка адреса. last_sr1 указывает на переменную для диагностики. */
I2cProbeStatus i2c1_probe(uint8_t address, volatile uint32_t *last_sr1);

/* Передача последовательности байтов устройству с 7-битным адресом. */
bool i2c1_write(uint8_t address, const uint8_t *data, size_t length);

/* Запись адреса регистра, повторный START и чтение данных. */
bool i2c1_read_registers(uint8_t address, uint8_t reg, uint8_t *data, size_t length);

/* Последний SR1 при ошибке передачи (для отладчика). */
extern volatile uint32_t i2c_transfer_error_sr1;

#endif
