#ifndef SELF_AIM_LOGIC_H
#define SELF_AIM_LOGIC_H

#include "struct_typedef.h"
#include "remote_control.h"

#define SELF_AIM_ENABLE 1

#define SELF_AIM_AUTO_FIRE 0

#define SELF_AIM_DEFAULT_ON 1

#define SELF_AIM_TOGGLE_KEY KEY_PRESSED_OFFSET_G

#define SELF_AIM_RC_CENTER_BAND 25

#define SELF_AIM_RC_STABLE_BAND 3

#define SELF_AIM_RC_STABLE_TIME_MS 500u

#define SELF_AIM_MOUSE_BAND 3

#define SELF_AIM_MAX_SET_SPEED 4.0f

#define SELF_AIM_CONTROL_TIME_MS 1u

#define SELF_AIM_MAX_ADD_ANGLE (SELF_AIM_MAX_SET_SPEED * SELF_AIM_CONTROL_TIME_MS * 0.001f)

typedef enum {
    SELF_AIM_STATE_OFF = 0,
    SELF_AIM_STATE_STANDBY,
    SELF_AIM_STATE_TRACKING,
} self_aim_state_e;

typedef struct
{
    bool_t active;        
    fp32 add_yaw;         
    fp32 add_pitch;       
    bool_t fire_request;  
} self_aim_output_t;

typedef struct
{
    self_aim_state_e state;
    bool_t enabled;
    bool_t center_ok;
    bool_t stable_ok;
    bool_t vision_ok;
    uint32_t stable_ms;
    int16_t yaw_ch;
    int16_t pitch_ch;
} self_aim_debug_t;

void self_aim_init(void);

void self_aim_update(const RC_ctrl_t *rc, fp32 yaw_set, fp32 pitch_set, bool_t gimbal_ready);

const self_aim_output_t *self_aim_get_output(void);
const self_aim_debug_t *self_aim_get_debug(void);
bool_t self_aim_is_enabled(void);
bool_t self_aim_is_fire_request(void);
void self_aim_set_enabled(bool_t enabled);

#endif
