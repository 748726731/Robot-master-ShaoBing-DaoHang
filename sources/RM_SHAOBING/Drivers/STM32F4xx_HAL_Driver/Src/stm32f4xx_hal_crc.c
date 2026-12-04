/*
  * Copyright (c) 2016 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
 */

#include "stm32f4xx_hal.h"

#ifdef HAL_CRC_MODULE_ENABLED

HAL_StatusTypeDef HAL_CRC_Init(CRC_HandleTypeDef *hcrc)
{

  if (hcrc == NULL)
  {
    return HAL_ERROR;
  }

  assert_param(IS_CRC_ALL_INSTANCE(hcrc->Instance));

  if (hcrc->State == HAL_CRC_STATE_RESET)
  {

    hcrc->Lock = HAL_UNLOCKED;

    HAL_CRC_MspInit(hcrc);
  }

  hcrc->State = HAL_CRC_STATE_READY;

  return HAL_OK;
}

HAL_StatusTypeDef HAL_CRC_DeInit(CRC_HandleTypeDef *hcrc)
{

  if (hcrc == NULL)
  {
    return HAL_ERROR;
  }

  assert_param(IS_CRC_ALL_INSTANCE(hcrc->Instance));

  if (hcrc->State == HAL_CRC_STATE_BUSY)
  {
    return HAL_BUSY;
  }

  hcrc->State = HAL_CRC_STATE_BUSY;

  __HAL_CRC_DR_RESET(hcrc);

  __HAL_CRC_SET_IDR(hcrc, 0);

  HAL_CRC_MspDeInit(hcrc);

  hcrc->State = HAL_CRC_STATE_RESET;

  __HAL_UNLOCK(hcrc);

  return HAL_OK;
}

__weak void HAL_CRC_MspInit(CRC_HandleTypeDef *hcrc)
{

  UNUSED(hcrc);

}

__weak void HAL_CRC_MspDeInit(CRC_HandleTypeDef *hcrc)
{

  UNUSED(hcrc);

}

uint32_t HAL_CRC_Accumulate(CRC_HandleTypeDef *hcrc, uint32_t pBuffer[], uint32_t BufferLength)
{
  uint32_t index;       
  uint32_t temp = 0U;   

  hcrc->State = HAL_CRC_STATE_BUSY;

  for (index = 0U; index < BufferLength; index++)
  {
    hcrc->Instance->DR = pBuffer[index];
  }
  temp = hcrc->Instance->DR;

  hcrc->State = HAL_CRC_STATE_READY;

  return temp;
}

uint32_t HAL_CRC_Calculate(CRC_HandleTypeDef *hcrc, uint32_t pBuffer[], uint32_t BufferLength)
{
  uint32_t index;       
  uint32_t temp = 0U;   

  hcrc->State = HAL_CRC_STATE_BUSY;

  __HAL_CRC_DR_RESET(hcrc);

  for (index = 0U; index < BufferLength; index++)
  {
    hcrc->Instance->DR = pBuffer[index];
  }
  temp = hcrc->Instance->DR;

  hcrc->State = HAL_CRC_STATE_READY;

  return temp;
}

HAL_CRC_StateTypeDef HAL_CRC_GetState(const CRC_HandleTypeDef *hcrc)
{

  return hcrc->State;
}

#endif  
