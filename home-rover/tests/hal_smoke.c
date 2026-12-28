#include <assert.h>
#include "hal.h"
int main(void) {
 int value=0, ready=0;
 hr_motion_command_t cmd={100,0,100};
 assert(hr_hal_init()==HR_OK);
 assert(hr_gpio_read(0,&value)==HR_ERR_UNSUPPORTED);
 assert(hr_gpio_write(0,1)==HR_ERR_UNSUPPORTED);
 assert(hr_camera_ptz_move(0,0,100)==HR_ERR_UNSUPPORTED);
 assert(hr_audio_status(&ready)==HR_ERR_UNSUPPORTED);
 assert(hr_motion_command(&cmd)==HR_ERR_UNSUPPORTED);
 assert(hr_motion_stop()==HR_ERR_UNSUPPORTED);
 return 0;
}
