#include "self_aim_logic.h"

#include "arm_math.h"
#include "gimbal_task.h"
#include "main.h"
#include "user_lib.h"
#include "vision_usart_task.h"

static self_aim_output_t self_aim_output;
static self_aim_debug_t self_aim_debug;

static bool_t self_aim_initialized = 0;
static bool_t self_aim_enabled = SELF_AIM_DEFAULT_ON;
static self_aim_state_e self_aim_state = SELF_AIM_STATE_STANDBY;

static bool_t self_aim_toggle_last = 0;

static bool_t self_aim_need_recenter = 0;

static int16_t self_aim_ref_yaw_ch = 0;
static int16_t self_aim_ref_pitch_ch = 0;
static uint32_t self_aim_stable_tick = 0;

static int16_t self_aim_abs(int16_t value)
{
    return (value < 0) ? (int16_t)(-value) : value;
}

static void self_aim_reset_stable(uint32_t now_tick, int16_t yaw_ch, int16_t pitch_ch)
{
    self_aim_ref_yaw_ch = yaw_ch;
    self_aim_ref_pitch_ch = pitch_ch;
    self_aim_stable_tick = now_tick;
}

void self_aim_init(void)
{
    self_aim_output.active = 0;
    self_aim_output.add_yaw = 0.0f;
    self_aim_output.add_pitch = 0.0f;
    self_aim_output.fire_request = 0;

    self_aim_enabled = SELF_AIM_DEFAULT_ON;
    self_aim_state = self_aim_enabled ? SELF_AIM_STATE_STANDBY : SELF_AIM_STATE_OFF;
    self_aim_toggle_last = 0;
    self_aim_need_recenter = 0;

    self_aim_ref_yaw_ch = 0;
    self_aim_ref_pitch_ch = 0;
    self_aim_stable_tick = HAL_GetTick();

    self_aim_debug.state = self_aim_state;
    self_aim_debug.enabled = self_aim_enabled;
    self_aim_debug.center_ok = 0;
    self_aim_debug.stable_ok = 0;
    self_aim_debug.vision_ok = 0;
    self_aim_debug.stable_ms = 0;
    self_aim_debug.yaw_ch = 0;
    self_aim_debug.pitch_ch = 0;

    self_aim_initialized = 1;
}

void self_aim_update(const RC_ctrl_t *rc, fp32 yaw_set, fp32 pitch_set, bool_t gimbal_ready)
{
    self_aim_output.active = 0;
    self_aim_output.add_yaw = 0.0f;
    self_aim_output.add_pitch = 0.0f;
    self_aim_output.fire_request = 0;

#if SELF_AIM_ENABLE
    vision_cmd_t vision_cmd;
    uint32_t now_tick;
    int16_t yaw_ch = 0;
    int16_t pitch_ch = 0;
    bool_t toggle_pressed;
    bool_t center_ok = 0;
    bool_t stable_ok = 0;
    bool_t mouse_active = 0;
    bool_t manual_active = 0;
    bool_t vision_ok = 0;
    bool_t hands_off = 0;
    bool_t allowed = 0;
    bool_t stay_allowed = 0;
    fp32 yaw_add;
    fp32 pitch_add;

    if (!self_aim_initialized)
    {
        self_aim_init();
    }

    now_tick = HAL_GetTick();

    if (rc == 0)
    {
        self_aim_state = SELF_AIM_STATE_STANDBY;
        self_aim_debug.state = self_aim_state;
        self_aim_debug.enabled = self_aim_enabled;
        self_aim_debug.center_ok = 0;
        self_aim_debug.stable_ok = 0;
        self_aim_debug.vision_ok = 0;
        self_aim_debug.stable_ms = 0;
        self_aim_debug.yaw_ch = 0;
        self_aim_debug.pitch_ch = 0;
        return;
    }

    yaw_ch = rc->rc.ch[YAW_CHANNEL];
    pitch_ch = rc->rc.ch[PITCH_CHANNEL];

    toggle_pressed = (((rc->key.v & SELF_AIM_TOGGLE_KEY) != 0) && (!self_aim_toggle_last)) ? 1 : 0;
    self_aim_toggle_last = ((rc->key.v & SELF_AIM_TOGGLE_KEY) != 0) ? 1 : 0;

    if (toggle_pressed)
    {
        self_aim_enabled = self_aim_enabled ? 0 : 1;
        self_aim_state = SELF_AIM_STATE_STANDBY;
        self_aim_need_recenter = 0;
        self_aim_reset_stable(now_tick, yaw_ch, pitch_ch);
    }

    if (!gimbal_ready)
    {
        self_aim_state = SELF_AIM_STATE_STANDBY;
        self_aim_reset_stable(now_tick, yaw_ch, pitch_ch);

        self_aim_debug.state = self_aim_state;
        self_aim_debug.enabled = self_aim_enabled;
        self_aim_debug.center_ok = 0;
        self_aim_debug.stable_ok = 0;
        self_aim_debug.vision_ok = 0;
        self_aim_debug.stable_ms = 0;
        self_aim_debug.yaw_ch = yaw_ch;
        self_aim_debug.pitch_ch = pitch_ch;
        return;
    }

    center_ok = ((self_aim_abs(yaw_ch) <= SELF_AIM_RC_CENTER_BAND) &&
                 (self_aim_abs(pitch_ch) <= SELF_AIM_RC_CENTER_BAND))
                    ? 1
                    : 0;

    if ((!center_ok) ||
        (self_aim_abs((int16_t)(yaw_ch - self_aim_ref_yaw_ch)) > SELF_AIM_RC_STABLE_BAND) ||
        (self_aim_abs((int16_t)(pitch_ch - self_aim_ref_pitch_ch)) > SELF_AIM_RC_STABLE_BAND))
    {
        self_aim_reset_stable(now_tick, yaw_ch, pitch_ch);
    }

    mouse_active = ((self_aim_abs(rc->mouse.x) > SELF_AIM_MOUSE_BAND) ||
                    (self_aim_abs(rc->mouse.y) > SELF_AIM_MOUSE_BAND))
                       ? 1
                       : 0;
    manual_active = (mouse_active || ((rc->key.v & TURN_KEYBOARD) != 0)) ? 1 : 0;

    if (manual_active)
    {
        self_aim_reset_stable(now_tick, yaw_ch, pitch_ch);
    }

    stable_ok = ((uint32_t)(now_tick - self_aim_stable_tick) >= SELF_AIM_RC_STABLE_TIME_MS) ? 1 : 0;

    vision_comm_get_cmd(&vision_cmd);
    vision_ok = ((vision_is_online()) && (vision_cmd.mode != VISION_CMD_NONE)) ? 1 : 0;

    hands_off = (center_ok && stable_ok) ? 1 : 0;
    if (hands_off)
    {
        self_aim_need_recenter = 0;
    }

    allowed = (((self_aim_enabled && (!self_aim_need_recenter)) || hands_off) && (!manual_active)) ? 1 : 0;
    stay_allowed = (hands_off && (!manual_active)) ? 1 : 0;

    switch (self_aim_state)
    {
    case SELF_AIM_STATE_OFF:
        self_aim_state = SELF_AIM_STATE_STANDBY;
        break;

    case SELF_AIM_STATE_STANDBY:
        if (allowed && vision_ok)
        {
            self_aim_state = SELF_AIM_STATE_TRACKING;
        }
        break;

    case SELF_AIM_STATE_TRACKING:
        if ((!stay_allowed) || (!vision_ok))
        {

            if (!hands_off)
            {
                self_aim_need_recenter = 1;
            }
            self_aim_state = SELF_AIM_STATE_STANDBY;
            self_aim_reset_stable(now_tick, yaw_ch, pitch_ch);
        }
        break;

    default:
        self_aim_state = SELF_AIM_STATE_STANDBY;
        break;
    }

    if (self_aim_state == SELF_AIM_STATE_TRACKING)
    {
        yaw_add = rad_format(vision_cmd.yaw - yaw_set);
        pitch_add = rad_format(vision_cmd.pitch - pitch_set);

        self_aim_output.add_yaw = fp32_constrain(yaw_add, -SELF_AIM_MAX_ADD_ANGLE, SELF_AIM_MAX_ADD_ANGLE);
        self_aim_output.add_pitch = fp32_constrain(pitch_add, -SELF_AIM_MAX_ADD_ANGLE, SELF_AIM_MAX_ADD_ANGLE);
        self_aim_output.active = 1;

#if SELF_AIM_AUTO_FIRE
        self_aim_output.fire_request = (vision_cmd.mode == VISION_CMD_FIRE) ? 1 : 0;
#endif
    }

    self_aim_debug.state = self_aim_state;
    self_aim_debug.enabled = self_aim_enabled;
    self_aim_debug.center_ok = center_ok;
    self_aim_debug.stable_ok = stable_ok;
    self_aim_debug.vision_ok = vision_ok;
    self_aim_debug.stable_ms = (uint32_t)(now_tick - self_aim_stable_tick);
    self_aim_debug.yaw_ch = yaw_ch;
    self_aim_debug.pitch_ch = pitch_ch;
#else
    (void)rc;
    (void)yaw_set;
    (void)pitch_set;
    (void)gimbal_ready;
#endif
}

const self_aim_output_t *self_aim_get_output(void)
{
    return &self_aim_output;
}

const self_aim_debug_t *self_aim_get_debug(void)
{
    return &self_aim_debug;
}

bool_t self_aim_is_enabled(void)
{
    return self_aim_enabled;
}

bool_t self_aim_is_fire_request(void)
{
    return self_aim_output.fire_request;
}

void self_aim_set_enabled(bool_t enabled)
{
    self_aim_enabled = enabled ? 1 : 0;
    self_aim_state = SELF_AIM_STATE_STANDBY;
    self_aim_reset_stable(HAL_GetTick(), 0, 0);
}
