/*
  * Copyright (c) 2016 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
 */

#include "stm32f4xx_hal.h"

#if defined (RNG)

#ifdef HAL_RNG_MODULE_ENABLED

#define RNG_TIMEOUT_VALUE     2U

HAL_StatusTypeDef HAL_RNG_Init(RNG_HandleTypeDef *hrng)
{

  if (hrng == NULL)
  {
    return HAL_ERROR;
  }

  assert_param(IS_RNG_ALL_INSTANCE(hrng->Instance));

#if (USE_HAL_RNG_REGISTER_CALLBACKS == 1)
  if (hrng->State == HAL_RNG_STATE_RESET)
  {

    hrng->Lock = HAL_UNLOCKED;

    hrng->ReadyDataCallback  = HAL_RNG_ReadyDataCallback;   
    hrng->ErrorCallback      = HAL_RNG_ErrorCallback;       

    if (hrng->MspInitCallback == NULL)
    {
      hrng->MspInitCallback = HAL_RNG_MspInit;  
    }

    hrng->MspInitCallback(hrng);
  }
#else
  if (hrng->State == HAL_RNG_STATE_RESET)
  {

    hrng->Lock = HAL_UNLOCKED;

    HAL_RNG_MspInit(hrng);
  }
#endif  

  hrng->State = HAL_RNG_STATE_BUSY;

  __HAL_RNG_ENABLE(hrng);

  hrng->State = HAL_RNG_STATE_READY;

  hrng->ErrorCode = HAL_RNG_ERROR_NONE;

  return HAL_OK;
}

HAL_StatusTypeDef HAL_RNG_DeInit(RNG_HandleTypeDef *hrng)
{

  if (hrng == NULL)
  {
    return HAL_ERROR;
  }

  CLEAR_BIT(hrng->Instance->CR, RNG_CR_IE | RNG_CR_RNGEN);

  CLEAR_BIT(hrng->Instance->SR, RNG_SR_CEIS | RNG_SR_SEIS);

#if (USE_HAL_RNG_REGISTER_CALLBACKS == 1)
  if (hrng->MspDeInitCallback == NULL)
  {
    hrng->MspDeInitCallback = HAL_RNG_MspDeInit;  
  }

  hrng->MspDeInitCallback(hrng);
#else

  HAL_RNG_MspDeInit(hrng);
#endif  

  hrng->State = HAL_RNG_STATE_RESET;

  hrng->ErrorCode = HAL_RNG_ERROR_NONE;

  __HAL_UNLOCK(hrng);

  return HAL_OK;
}

__weak void HAL_RNG_MspInit(RNG_HandleTypeDef *hrng)
{

  UNUSED(hrng);

}

__weak void HAL_RNG_MspDeInit(RNG_HandleTypeDef *hrng)
{

  UNUSED(hrng);

}

#if (USE_HAL_RNG_REGISTER_CALLBACKS == 1)

HAL_StatusTypeDef HAL_RNG_RegisterCallback(RNG_HandleTypeDef *hrng, HAL_RNG_CallbackIDTypeDef CallbackID,
                                           pRNG_CallbackTypeDef pCallback)
{
  HAL_StatusTypeDef status = HAL_OK;

  if (pCallback == NULL)
  {

    hrng->ErrorCode = HAL_RNG_ERROR_INVALID_CALLBACK;
    return HAL_ERROR;
  }

  if (HAL_RNG_STATE_READY == hrng->State)
  {
    switch (CallbackID)
    {
      case HAL_RNG_ERROR_CB_ID :
        hrng->ErrorCallback = pCallback;
        break;

      case HAL_RNG_MSPINIT_CB_ID :
        hrng->MspInitCallback = pCallback;
        break;

      case HAL_RNG_MSPDEINIT_CB_ID :
        hrng->MspDeInitCallback = pCallback;
        break;

      default :

        hrng->ErrorCode = HAL_RNG_ERROR_INVALID_CALLBACK;

        status =  HAL_ERROR;
        break;
    }
  }
  else if (HAL_RNG_STATE_RESET == hrng->State)
  {
    switch (CallbackID)
    {
      case HAL_RNG_MSPINIT_CB_ID :
        hrng->MspInitCallback = pCallback;
        break;

      case HAL_RNG_MSPDEINIT_CB_ID :
        hrng->MspDeInitCallback = pCallback;
        break;

      default :

        hrng->ErrorCode = HAL_RNG_ERROR_INVALID_CALLBACK;

        status =  HAL_ERROR;
        break;
    }
  }
  else
  {

    hrng->ErrorCode = HAL_RNG_ERROR_INVALID_CALLBACK;

    status =  HAL_ERROR;
  }

  return status;
}

HAL_StatusTypeDef HAL_RNG_UnRegisterCallback(RNG_HandleTypeDef *hrng, HAL_RNG_CallbackIDTypeDef CallbackID)
{
  HAL_StatusTypeDef status = HAL_OK;

  if (HAL_RNG_STATE_READY == hrng->State)
  {
    switch (CallbackID)
    {
      case HAL_RNG_ERROR_CB_ID :
        hrng->ErrorCallback = HAL_RNG_ErrorCallback;           
        break;

      case HAL_RNG_MSPINIT_CB_ID :
        hrng->MspInitCallback = HAL_RNG_MspInit;               
        break;

      case HAL_RNG_MSPDEINIT_CB_ID :
        hrng->MspDeInitCallback = HAL_RNG_MspDeInit;           
        break;

      default :

        hrng->ErrorCode = HAL_RNG_ERROR_INVALID_CALLBACK;

        status =  HAL_ERROR;
        break;
    }
  }
  else if (HAL_RNG_STATE_RESET == hrng->State)
  {
    switch (CallbackID)
    {
      case HAL_RNG_MSPINIT_CB_ID :
        hrng->MspInitCallback = HAL_RNG_MspInit;               
        break;

      case HAL_RNG_MSPDEINIT_CB_ID :
        hrng->MspDeInitCallback = HAL_RNG_MspDeInit;           
        break;

      default :

        hrng->ErrorCode = HAL_RNG_ERROR_INVALID_CALLBACK;

        status =  HAL_ERROR;
        break;
    }
  }
  else
  {

    hrng->ErrorCode = HAL_RNG_ERROR_INVALID_CALLBACK;

    status =  HAL_ERROR;
  }

  return status;
}

HAL_StatusTypeDef HAL_RNG_RegisterReadyDataCallback(RNG_HandleTypeDef *hrng, pRNG_ReadyDataCallbackTypeDef pCallback)
{
  HAL_StatusTypeDef status = HAL_OK;

  if (pCallback == NULL)
  {

    hrng->ErrorCode = HAL_RNG_ERROR_INVALID_CALLBACK;
    return HAL_ERROR;
  }

  __HAL_LOCK(hrng);

  if (HAL_RNG_STATE_READY == hrng->State)
  {
    hrng->ReadyDataCallback = pCallback;
  }
  else
  {

    hrng->ErrorCode = HAL_RNG_ERROR_INVALID_CALLBACK;

    status =  HAL_ERROR;
  }

  __HAL_UNLOCK(hrng);
  return status;
}

HAL_StatusTypeDef HAL_RNG_UnRegisterReadyDataCallback(RNG_HandleTypeDef *hrng)
{
  HAL_StatusTypeDef status = HAL_OK;

  __HAL_LOCK(hrng);

  if (HAL_RNG_STATE_READY == hrng->State)
  {
    hrng->ReadyDataCallback = HAL_RNG_ReadyDataCallback;  
  }
  else
  {

    hrng->ErrorCode = HAL_RNG_ERROR_INVALID_CALLBACK;

    status =  HAL_ERROR;
  }

  __HAL_UNLOCK(hrng);
  return status;
}

#endif  

HAL_StatusTypeDef HAL_RNG_GenerateRandomNumber(RNG_HandleTypeDef *hrng, uint32_t *random32bit)
{
  uint32_t tickstart;
  HAL_StatusTypeDef status = HAL_OK;

  __HAL_LOCK(hrng);

  if (hrng->State == HAL_RNG_STATE_READY)
  {

    hrng->State = HAL_RNG_STATE_BUSY;

    tickstart = HAL_GetTick();

    while (__HAL_RNG_GET_FLAG(hrng, RNG_FLAG_DRDY) == RESET)
    {
      if ((HAL_GetTick() - tickstart) > RNG_TIMEOUT_VALUE)
      {

        if (__HAL_RNG_GET_FLAG(hrng, RNG_FLAG_DRDY) == RESET)
        {
          hrng->State = HAL_RNG_STATE_READY;
          hrng->ErrorCode = HAL_RNG_ERROR_TIMEOUT;

          __HAL_UNLOCK(hrng);
          return HAL_ERROR;
        }
      }
    }

    hrng->RandomNumber = hrng->Instance->DR;
    *random32bit = hrng->RandomNumber;

    hrng->State = HAL_RNG_STATE_READY;
  }
  else
  {
    hrng->ErrorCode = HAL_RNG_ERROR_BUSY;
    status = HAL_ERROR;
  }

  __HAL_UNLOCK(hrng);

  return status;
}

HAL_StatusTypeDef HAL_RNG_GenerateRandomNumber_IT(RNG_HandleTypeDef *hrng)
{
  HAL_StatusTypeDef status = HAL_OK;

  __HAL_LOCK(hrng);

  if (hrng->State == HAL_RNG_STATE_READY)
  {

    hrng->State = HAL_RNG_STATE_BUSY;

    __HAL_RNG_ENABLE_IT(hrng);
  }
  else
  {

    __HAL_UNLOCK(hrng);

    hrng->ErrorCode = HAL_RNG_ERROR_BUSY;
    status = HAL_ERROR;
  }

  return status;
}

uint32_t HAL_RNG_GetRandomNumber(RNG_HandleTypeDef *hrng)
{
  if (HAL_RNG_GenerateRandomNumber(hrng, &(hrng->RandomNumber)) == HAL_OK)
  {
    return hrng->RandomNumber;
  }
  else
  {
    return 0U;
  }
}

uint32_t HAL_RNG_GetRandomNumber_IT(RNG_HandleTypeDef *hrng)
{
  uint32_t random32bit = 0U;

  __HAL_LOCK(hrng);

  hrng->State = HAL_RNG_STATE_BUSY;

  random32bit = hrng->Instance->DR;

  __HAL_RNG_ENABLE_IT(hrng);

  return random32bit;
}

void HAL_RNG_IRQHandler(RNG_HandleTypeDef *hrng)
{
  uint32_t rngclockerror = 0U;
  uint32_t itflag   = hrng->Instance->SR;

  if ((itflag & RNG_IT_CEI) == RNG_IT_CEI)
  {

    hrng->ErrorCode = HAL_RNG_ERROR_CLOCK;
    rngclockerror = 1U;
  }
  else if ((itflag & RNG_IT_SEI) == RNG_IT_SEI)
  {

    hrng->ErrorCode = HAL_RNG_ERROR_SEED;
    rngclockerror = 1U;
  }
  else
  {

  }

  if (rngclockerror == 1U)
  {

    hrng->State = HAL_RNG_STATE_ERROR;

#if (USE_HAL_RNG_REGISTER_CALLBACKS == 1)

    hrng->ErrorCallback(hrng);
#else

    HAL_RNG_ErrorCallback(hrng);
#endif  

    __HAL_RNG_CLEAR_IT(hrng, RNG_IT_CEI | RNG_IT_SEI);

    return;
  }

  if ((itflag & RNG_IT_DRDY) == RNG_IT_DRDY)
  {

    __HAL_RNG_DISABLE_IT(hrng);

    hrng->RandomNumber = hrng->Instance->DR;

    if (hrng->State != HAL_RNG_STATE_ERROR)
    {

      hrng->State = HAL_RNG_STATE_READY;

      __HAL_UNLOCK(hrng);

#if (USE_HAL_RNG_REGISTER_CALLBACKS == 1)

      hrng->ReadyDataCallback(hrng, hrng->RandomNumber);
#else

      HAL_RNG_ReadyDataCallback(hrng, hrng->RandomNumber);
#endif  
    }
  }
}

uint32_t HAL_RNG_ReadLastRandomNumber(const RNG_HandleTypeDef *hrng)
{
  return (hrng->RandomNumber);
}

__weak void HAL_RNG_ReadyDataCallback(RNG_HandleTypeDef *hrng, uint32_t random32bit)
{

  UNUSED(hrng);
  UNUSED(random32bit);

}

__weak void HAL_RNG_ErrorCallback(RNG_HandleTypeDef *hrng)
{

  UNUSED(hrng);

}

HAL_RNG_StateTypeDef HAL_RNG_GetState(const RNG_HandleTypeDef *hrng)
{
  return hrng->State;
}

uint32_t HAL_RNG_GetError(const RNG_HandleTypeDef *hrng)
{

  return hrng->ErrorCode;
}

#endif  

#endif  
