#include "main.h"
#include "i2c_scanner.h"

#define I2C_SCAN_STARTUP_MS 50u
#define I2C_SCAN_SPACING_MS  2u

volatile I2cScanResult i2c_scan_result;

static uint32_t last_probe_tick;
static uint8_t next_address;

void i2c_scanner_start(void)
{
    i2c_scan_result.found_count = 0u;
    i2c_scan_result.last_address = 0u;
    i2c_scan_result.init_status = I2C_INIT_NOT_STARTED;
    i2c_scan_result.last_status = I2C_PROBE_IDLE;
    i2c_scan_result.last_sr1 = 0u;
    i2c_scan_result.state = I2C_SCAN_RUNNING;

    delay_ms(I2C_SCAN_STARTUP_MS);
    i2c_scan_result.init_status = i2c1_init();
    if (i2c_scan_result.init_status != I2C_INIT_OK)
    {
        i2c_scan_result.last_status = I2C_PROBE_TIMEOUT;
        i2c_scan_result.last_sr1 = I2C1->SR1;
        i2c_scan_result.state = I2C_SCAN_BUS_ERROR;
        return;
    }

    next_address = I2C_SCAN_FIRST_ADDRESS;
    last_probe_tick = milliseconds;
}

void i2c_scanner_poll(void)
{
    if (i2c_scan_result.state != I2C_SCAN_RUNNING ||
        milliseconds - last_probe_tick < I2C_SCAN_SPACING_MS)
    {
        return;
    }

    i2c_scan_result.last_address = next_address;
    const I2cProbeStatus status = i2c1_probe(next_address, &i2c_scan_result.last_sr1);
    i2c_scan_result.last_status = status;
    last_probe_tick = milliseconds;

    if (status == I2C_PROBE_ACK)
    {
        i2c_scan_result.found_addresses[i2c_scan_result.found_count] = next_address;
        ++i2c_scan_result.found_count;
    }
    else if (status != I2C_PROBE_NACK)
    {
        /* При ошибке останавливаем сканирование и освобождаем I2C. */
        i2c1_reset();
        i2c_scan_result.state = I2C_SCAN_BUS_ERROR;
        return;
    }

    if (next_address == I2C_SCAN_LAST_ADDRESS)
    {
        i2c_scan_result.state = I2C_SCAN_COMPLETE;
    }
    else
    {
        ++next_address;
    }
}
