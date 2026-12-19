#ifndef I2C_SCANNER_H
#define I2C_SCANNER_H

#include "i2c1.h"

#define I2C_SCAN_FIRST_ADDRESS 0x08u
#define I2C_SCAN_LAST_ADDRESS  0x77u
#define I2C_SCAN_ADDRESS_COUNT (I2C_SCAN_LAST_ADDRESS - I2C_SCAN_FIRST_ADDRESS + 1u)

typedef enum
{
    I2C_SCAN_IDLE,
    I2C_SCAN_RUNNING,
    I2C_SCAN_COMPLETE,
    I2C_SCAN_BUS_ERROR
} I2cScanState;

typedef struct
{
    I2cScanState state;
    I2cInitStatus init_status;
    I2cProbeStatus last_status;
    uint32_t last_sr1;
    uint8_t last_address;
    uint8_t found_count;
    uint8_t found_addresses[I2C_SCAN_ADDRESS_COUNT];
} I2cScanResult;

/* Debugger result: the first found_count entries contain device addresses. */
extern volatile I2cScanResult i2c_scan_result;

void i2c_scanner_start(void);
void i2c_scanner_poll(void);

#endif
