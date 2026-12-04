#ifndef VISION_USART_TASK_H
#define VISION_USART_TASK_H

#include "struct_typedef.h"

#define VISION_HEAD_0        0x53u  
#define VISION_HEAD_1        0x50u  

#define VISION_RX_FRAME_SIZE 29u  
#define VISION_TX_FRAME_SIZE 43u  

#define VISION_OFFLINE_TIMEOUT_MS 100u

#define VISION_RX_BYTE_TIMEOUT_MS 5u

#define VISION_STATE_IDLE       0u
#define VISION_STATE_AUTO_AIM   1u
#define VISION_STATE_SMALL_BUFF 2u
#define VISION_STATE_BIG_BUFF   3u

#define VISION_CMD_NONE    0u  
#define VISION_CMD_CONTROL 1u  
#define VISION_CMD_FIRE    2u  

#pragma pack(push, 1)

typedef struct
{
    uint8_t head[2];  
    uint8_t mode;     
    fp32 yaw;         
    fp32 yaw_vel;     
    fp32 yaw_acc;     
    fp32 pitch;       
    fp32 pitch_vel;
    fp32 pitch_acc;
    uint16_t crc16;
} vision_cmd_t;

typedef struct
{
    uint8_t head[2];  
    uint8_t mode;     
    fp32 q[4];        
    fp32 yaw;         
    fp32 yaw_vel;     
    fp32 pitch;       
    fp32 pitch_vel;
    fp32 bullet_speed;      
    uint16_t bullet_count;  
    uint16_t crc16;
} vision_state_t;

#pragma pack(pop)

typedef char vision_cmd_size_check[(sizeof(vision_cmd_t) == VISION_RX_FRAME_SIZE) ? 1 : -1];
typedef char vision_state_size_check[(sizeof(vision_state_t) == VISION_TX_FRAME_SIZE) ? 1 : -1];

extern void vision_comm_init(void);

extern void vision_comm_send(const vision_state_t *state);

extern void vision_comm_rx_cplt(void);

extern void vision_comm_rx_error(void);

extern void vision_comm_rx_byte(uint8_t byte);

extern void vision_comm_update(void);

extern bool_t vision_is_online(void);

extern void vision_comm_get_cmd(vision_cmd_t *cmd);

extern void vision_usart_task(void const *argument);

#endif  
