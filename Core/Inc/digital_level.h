#ifndef DIGITAL_LEVEL_H
#define DIGITAL_LEVEL_H

#include "mpu6050.h"

typedef enum
{
    LEVEL_WAITING,
    LEVEL_OLED_ERROR,
    LEVEL_MPU_ERROR,
    LEVEL_RUNNING
} LevelState;

typedef struct
{
    LevelState state;
    Acceleration acceleration;
    float angle_x;
    float angle_y;
    uint32_t sample_count;
} LevelResult;

extern volatile LevelResult level_result;

/* Работа уровня до ошибки связи. При ошибке main перезапускает шину. */
void digital_level_run(void);

#endif
