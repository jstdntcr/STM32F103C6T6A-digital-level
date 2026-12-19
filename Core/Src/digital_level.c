#include "digital_level.h"
#include "oled.h"
#include "main.h"
#include <math.h>

#define RAD_TO_DEG 57.2957795f
#define LEVEL_TOLERANCE_DEG 1.0f
#define DISPLAY_DELAY_MS 100u

volatile LevelResult level_result;

/* Format the angle as X +012.3 without floating-point printf. */
static void format_angle(char axis, float angle, char text[9])
{
    const unsigned int tenths = (unsigned int)(fabsf(angle) * 10.0f + 0.5f);
    text[0] = axis;
    text[1] = ' ';
    text[2] = angle < 0.0f ? '-' : '+';
    text[3] = '0' + (tenths / 1000u) % 10u;
    text[4] = '0' + (tenths / 100u) % 10u;
    text[5] = '0' + (tenths / 10u) % 10u;
    text[6] = '.';
    text[7] = '0' + tenths % 10u;
    text[8] = '\0';
}

static bool show_angles(float angle_x, float angle_y)
{
    char line_x[9];
    char line_y[9];
    format_angle('X', angle_x, line_x);
    format_angle('Y', angle_y, line_y);

    oled_clear();
    oled_draw_text(25u, 0u, "DIGITAL LEVEL", 1u);
    oled_draw_text(8u, 15u, line_x, 2u);
    oled_draw_text(108u, 19u, "DEG", 1u);
    oled_draw_text(8u, 35u, line_y, 2u);
    oled_draw_text(108u, 39u, "DEG", 1u);

    const bool horizontal = fabsf(angle_x) <= LEVEL_TOLERANCE_DEG &&
                            fabsf(angle_y) <= LEVEL_TOLERANCE_DEG;
    oled_draw_text(49u, 56u, horizontal ? "LEVEL" : "TILT", 1u);
    return oled_update();
}

static void show_mpu_error(void)
{
    oled_clear();
    oled_draw_text(25u, 0u, "DIGITAL LEVEL", 1u);
    oled_draw_text(10u, 24u, "MPU ERROR", 2u);
    oled_update();
}

void digital_level_run(void)
{
    level_result.state = LEVEL_WAITING;
    if (!oled_init())
    {
        level_result.state = LEVEL_OLED_ERROR;
        return;
    }
    if (!mpu6050_init())
    {
        level_result.state = LEVEL_MPU_ERROR;
        show_mpu_error();
        return;
    }

    level_result.state = LEVEL_RUNNING;
    level_result.sample_count = 0u;
    while (1)
    {
        Acceleration accel;
        if (!mpu6050_read_acceleration(&accel))
        {
            level_result.state = LEVEL_MPU_ERROR;
            show_mpu_error();
            return;
        }
        level_result.acceleration = accel;

        /* When stationary, the accelerometer measures the projection of gravity.
           atan2 returns the angle in radians; convert it to degrees. */
        const float x = accel.x;
        const float y = accel.y;
        const float z = accel.z;
        const float angle_x = atan2f(y, z) * RAD_TO_DEG;
        const float angle_y = atan2f(-x, sqrtf(y * y + z * z)) * RAD_TO_DEG;
        level_result.angle_x = angle_x;
        level_result.angle_y = angle_y;
        ++level_result.sample_count;

        if (!show_angles(angle_x, angle_y))
        {
            level_result.state = LEVEL_OLED_ERROR;
            return;
        }
        delay_ms(DISPLAY_DELAY_MS);
    }
}
