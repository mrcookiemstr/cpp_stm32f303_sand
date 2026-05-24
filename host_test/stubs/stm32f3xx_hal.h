#pragma once

#include <cstdint>

typedef enum {
    HAL_OK = 0x00U,
    HAL_ERROR = 0x01U,
    HAL_BUSY = 0x02U,
    HAL_TIMEOUT = 0x03U,
} HAL_StatusTypeDef;

typedef struct {
    void* Instance;
} I2C_HandleTypeDef;

extern "C" HAL_StatusTypeDef HAL_I2C_Master_Transmit(
    I2C_HandleTypeDef* hi2c,
    uint16_t DevAddress,
    uint8_t* pData,
    uint16_t Size,
    uint32_t Timeout);

extern "C" HAL_StatusTypeDef HAL_I2C_Master_Receive(
    I2C_HandleTypeDef* hi2c,
    uint16_t DevAddress,
    uint8_t* pData,
    uint16_t Size,
    uint32_t Timeout);

extern "C" HAL_StatusTypeDef HAL_I2C_IsDeviceReady(
    I2C_HandleTypeDef* hi2c,
    uint16_t DevAddress,
    uint32_t Trials,
    uint32_t Timeout);

