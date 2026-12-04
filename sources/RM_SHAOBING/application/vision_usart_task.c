#include "vision_usart_task.h"

#include "cmsis_os.h"
#include "main.h"

#include "CRC8_CRC16.h"
#include "INS_task.h"
#include "bsp_usart.h"
#include "gimbal_task.h"
#include "referee.h"
#include "shoot.h"

#include <string.h>

#define VISION_TASK_INIT_TIME_MS 300u
#define VISION_TASK_PERIOD_MS 1u
#define VISION_SEND_DIV 10u

#define VISION_DEFAULT_BULLET_SPEED 24.0f

extern UART_HandleTypeDef huart1;
extern DMA_HandleTypeDef hdma_usart1_tx;

static vision_cmd_t vision_cmd_staging;
static volatile uint8_t vision_cmd_pending = 0;

static vision_cmd_t vision_cmd_active;

static vision_state_t vision_tx_data;

static uint8_t vision_rx_buf[VISION_RX_FRAME_SIZE];
static uint16_t vision_rx_index = 0;
static volatile uint32_t vision_rx_last_byte_tick = 0;

static uint8_t vision_rx_it_byte = 0;

static volatile uint8_t vision_rx_valid = 0;
static volatile uint32_t vision_last_rx_tick = 0;

static void vision_comm_parse_byte(uint8_t byte)
{
    uint32_t now_tick = HAL_GetTick();

    if ((vision_rx_index > 0) && ((uint32_t)(now_tick - vision_rx_last_byte_tick) > VISION_RX_BYTE_TIMEOUT_MS))
    {
        vision_rx_index = 0;
    }
    vision_rx_last_byte_tick = now_tick;

    if (vision_rx_index == 0)
    {
        if (byte == VISION_HEAD_0)
        {
            vision_rx_buf[vision_rx_index++] = byte;
        }
        return;
    }

    if (vision_rx_index == 1)
    {
        if (byte == VISION_HEAD_1)
        {
            vision_rx_buf[vision_rx_index++] = byte;
        }
        else
        {

            vision_rx_index = (byte == VISION_HEAD_0) ? 1 : 0;
            if (vision_rx_index == 1)
            {
                vision_rx_buf[0] = byte;
            }
        }
        return;
    }

    vision_rx_buf[vision_rx_index++] = byte;

    if (vision_rx_index >= VISION_RX_FRAME_SIZE)
    {
        if (verify_CRC16_check_sum(vision_rx_buf, VISION_RX_FRAME_SIZE))
        {
            memcpy(&vision_cmd_staging, vision_rx_buf, sizeof(vision_cmd_t));
            vision_cmd_pending = 1;
            vision_rx_valid = 1;
            vision_last_rx_tick = HAL_GetTick();
        }
        vision_rx_index = 0;
    }
}

void vision_comm_init(void)
{
    vision_rx_index = 0;
    vision_rx_last_byte_tick = 0;
    vision_cmd_pending = 0;
    vision_rx_valid = 0;
    vision_last_rx_tick = 0;
    memset(&vision_cmd_staging, 0, sizeof(vision_cmd_staging));
    memset(&vision_cmd_active, 0, sizeof(vision_cmd_active));
    memset(&vision_tx_data, 0, sizeof(vision_tx_data));

    hdma_usart1_tx.Instance->PAR = (uint32_t)(&(USART1->DR));
    SET_BIT(USART1->CR3, USART_CR3_DMAT);

    HAL_UART_Receive_IT(&huart1, &vision_rx_it_byte, 1);
}

void vision_comm_rx_byte(uint8_t byte)
{
    vision_comm_parse_byte(byte);
}

void vision_comm_rx_cplt(void)
{
    vision_comm_parse_byte(vision_rx_it_byte);

    HAL_UART_Receive_IT(&huart1, &vision_rx_it_byte, 1);
}

void vision_comm_rx_error(void)
{

    __HAL_UART_CLEAR_OREFLAG(&huart1);
    vision_rx_index = 0;
    HAL_UART_Receive_IT(&huart1, &vision_rx_it_byte, 1);
}

void vision_comm_update(void)
{

    taskENTER_CRITICAL();
    if (vision_cmd_pending)
    {
        vision_cmd_pending = 0;
        vision_cmd_active = vision_cmd_staging;
    }
    taskEXIT_CRITICAL();
}

bool_t vision_is_online(void)
{
    if (!vision_rx_valid)
    {
        return 0;
    }

    return ((uint32_t)(HAL_GetTick() - vision_last_rx_tick) < VISION_OFFLINE_TIMEOUT_MS) ? 1 : 0;
}

void vision_comm_get_cmd(vision_cmd_t *cmd)
{
    if (cmd == 0)
    {
        return;
    }

    taskENTER_CRITICAL();
    *cmd = vision_cmd_active;
    taskEXIT_CRITICAL();
}

void vision_comm_send(const vision_state_t *state)
{
    if (state == 0)
    {
        return;
    }

    vision_tx_data = *state;
    vision_tx_data.head[0] = VISION_HEAD_0;
    vision_tx_data.head[1] = VISION_HEAD_1;

    append_CRC16_check_sum((uint8_t *)&vision_tx_data, VISION_TX_FRAME_SIZE);

    usart1_tx_dma_enable((uint8_t *)&vision_tx_data, VISION_TX_FRAME_SIZE);
}

static void vision_send_state(void)
{
    static vision_state_t state;
    const fp32 *quat = get_INS_quat_point();
    const gimbal_motor_t *yaw_motor = get_yaw_motor_point();
    const gimbal_motor_t *pitch_motor = get_pitch_motor_point();
    fp32 bullet_speed;

    state.mode = VISION_STATE_AUTO_AIM;

    state.q[0] = quat[0];
    state.q[1] = quat[1];
    state.q[2] = quat[2];
    state.q[3] = quat[3];

    state.yaw = yaw_motor->absolute_angle;
    state.yaw_vel = yaw_motor->motor_gyro;
    state.pitch = pitch_motor->absolute_angle;
    state.pitch_vel = pitch_motor->motor_gyro;

    bullet_speed = get_bullet_speed();
    state.bullet_speed = (bullet_speed > 1.0f) ? bullet_speed : VISION_DEFAULT_BULLET_SPEED;
    state.bullet_count = get_shoot_bullet_count();

    vision_comm_send(&state);
}

void vision_usart_task(void const *argument)
{
    static uint8_t send_count = 0;

    (void)argument;

    vTaskDelay(VISION_TASK_INIT_TIME_MS);

    vision_comm_init();

    while (1)
    {
        vision_comm_update();

        if (++send_count >= VISION_SEND_DIV)
        {
            send_count = 0;
            vision_send_state();
        }

        vTaskDelay(VISION_TASK_PERIOD_MS);
    }
}
