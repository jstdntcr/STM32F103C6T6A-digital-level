#ifndef MPU6050_H
#define MPU6050_H

#include <stdbool.h>
#include <stdint.h>

#define MPU6050_ADDRESS 0x68u

typedef struct
{
    int16_t x;
    int16_t y;
    int16_t z;
} Acceleration;

/* Поддерживаются MPU-6050 и MPU-6500 с I2C-адресом 0x68. */
bool mpu6050_init(void);
bool mpu6050_read_acceleration(Acceleration *accel);

extern volatile uint8_t mpu6050_who_am_i;

#endif
