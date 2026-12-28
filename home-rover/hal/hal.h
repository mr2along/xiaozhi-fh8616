#ifndef HOME_ROVER_HAL_H
#define HOME_ROVER_HAL_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef enum {
 HR_OK=0, HR_ERR_UNSUPPORTED=-1, HR_ERR_INVALID=-2, HR_ERR_IO=-3,
 HR_ERR_DENIED=-4, HR_ERR_TIMEOUT=-5, HR_ERR_NOT_READY=-6
} hr_status_t;
typedef enum { HR_GPIO_INPUT=0, HR_GPIO_OUTPUT=1 } hr_gpio_direction_t;
typedef enum { HR_MOTION_STOP=0, HR_MOTION_FORWARD, HR_MOTION_REVERSE,
 HR_MOTION_TURN_LEFT, HR_MOTION_TURN_RIGHT } hr_motion_t;
typedef struct { int pin; hr_gpio_direction_t direction; int value; } hr_gpio_state_t;
typedef struct { int linear_mm_s; int angular_mrad_s; uint32_t duration_ms; } hr_motion_command_t;
hr_status_t hr_hal_init(void);
hr_status_t hr_gpio_read(int pin, int *value);
hr_status_t hr_gpio_write(int pin, int value);
hr_status_t hr_gpio_get_state(int pin, hr_gpio_state_t *state);
hr_status_t hr_camera_ptz_stop(void);
hr_status_t hr_camera_ptz_move(int pan_milli, int tilt_milli, uint32_t duration_ms);
hr_status_t hr_audio_play_file(const char *path);
hr_status_t hr_audio_status(int *ready);
hr_status_t hr_motion_stop(void);
hr_status_t hr_motion_command(const hr_motion_command_t *command);
#ifdef __cplusplus
}
#endif
#endif
