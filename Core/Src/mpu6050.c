#include "mpu6050.h"
#include "i2c1.h"
#include "main.h"

/* Registers shared by the MPU-6050 and MPU-6500. */
#define REG_SAMPLE_RATE  0x19u
#define REG_CONFIG       0x1Au
#define REG_ACCEL_CONFIG 0x1Cu
#define REG_ACCEL_CONFIG2 0x1Du  /* MPU-6500 only. */
#define REG_ACCEL_XOUT_H 0x3Bu
#define REG_PWR_MGMT_1   0x6Bu
#define REG_PWR_MGMT_2   0x6Cu
#define REG_WHO_AM_I     0x75u

#define MPU6050_ID 0x68u
#define MPU6500_ID 0x70u

volatile uint8_t mpu6050_who_am_i;

static bool write_register(uint8_t reg, uint8_t value)
{
    const uint8_t data[] = {reg, value};
    return i2c1_write(MPU6050_ADDRESS, data, sizeof(data));
}

bool mpu6050_init(void)
{
    uint8_t id = 0u;
    const bool read_ok = i2c1_read_registers(MPU6050_ADDRESS, REG_WHO_AM_I, &id, 1u);
    mpu6050_who_am_i = id;
    if (!read_ok || (id != MPU6050_ID && id != MPU6500_ID))
    {
        return false;
    }

    /* SLEEP = 0, clock source is the X-axis gyroscope PLL. */
    if (!write_register(REG_PWR_MGMT_1, 0x01u) ||
        !write_register(REG_PWR_MGMT_2, 0x00u))
    {
        return false;
    }
    delay_ms(100u);

    /* Sample rate 100 Hz, accelerometer range ±2g.
       On the MPU-6050, REG_CONFIG also sets the accelerometer filter to 44 Hz. */
    if (!write_register(REG_CONFIG, 0x03u) ||
        !write_register(REG_SAMPLE_RATE, 9u) ||
        !write_register(REG_ACCEL_CONFIG, 0x00u))
    {
        return false;
    }

    /* On the MPU-6500, a separate register sets the accelerometer filter (41 Hz). */
    if (id == MPU6500_ID)
    {
        return write_register(REG_ACCEL_CONFIG2, 0x03u);
    }
    return true;
}

bool mpu6050_read_acceleration(Acceleration *accel)
{
    uint8_t data[6];
    if (!i2c1_read_registers(MPU6050_ADDRESS, REG_ACCEL_XOUT_H, data, sizeof(data)))
    {
        return false;
    }

    /* Each axis is a signed 16-bit value, most significant byte first. */
    accel->x = (int16_t)(((uint16_t)data[0] << 8u) | data[1]);
    accel->y = (int16_t)(((uint16_t)data[2] << 8u) | data[3]);
    accel->z = (int16_t)(((uint16_t)data[4] << 8u) | data[5]);
    return true;
}
