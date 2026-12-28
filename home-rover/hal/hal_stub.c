#include "hal.h"
hr_status_t hr_hal_init(void) { return HR_OK; }
hr_status_t hr_gpio_read(int p,int *v) {(void)p;(void)v;return HR_ERR_UNSUPPORTED;}
hr_status_t hr_gpio_write(int p,int v) {(void)p;(void)v;return HR_ERR_UNSUPPORTED;}
hr_status_t hr_gpio_get_state(int p,hr_gpio_state_t *s) {(void)p;(void)s;return HR_ERR_UNSUPPORTED;}
hr_status_t hr_camera_ptz_stop(void) {return HR_ERR_UNSUPPORTED;}
hr_status_t hr_camera_ptz_move(int p,int t,uint32_t d) {(void)p;(void)t;(void)d;return HR_ERR_UNSUPPORTED;}
hr_status_t hr_audio_play_file(const char *p) {(void)p;return HR_ERR_UNSUPPORTED;}
hr_status_t hr_audio_status(int *r) {(void)r;return HR_ERR_UNSUPPORTED;}
hr_status_t hr_motion_stop(void) {return HR_ERR_UNSUPPORTED;}
hr_status_t hr_motion_command(const hr_motion_command_t *c) {(void)c;return HR_ERR_UNSUPPORTED;}
