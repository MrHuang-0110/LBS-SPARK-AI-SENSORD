/**
  ******************************************************************************
  * @file     bsp_gpio_led.c
  * @author   embedfire
  * @version  V1.0
  * @date     2024
  * @brief    led应用接口
  ******************************************************************************
  * @attention
  *
  * 实验平台：野火 ebf_py32f002b PY32开发板 
  * 论坛      ：http://www.firebbs.cn
  * 官网      ：https://embedfire.com/
  * 淘宝      ：https://yehuosm.tmall.com/
  *
  ******************************************************************************
  */
#include "led/bsp_gpio_led.h"
#include "bsp_systick_delay.h"
/* 触发 Pin */
#define TRIG_PORT GPIOA
#define TRIG_PIN  GPIO_PIN_5


/**
  * @brief  LED初始化
  * @param  无
  * @note  	无
  * @retval 无
  */
void Trigger_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitStruct.Pin = TRIG_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(TRIG_PORT, &GPIO_InitStruct);
}

void Trigger_Send(void)
{
    HAL_GPIO_WritePin(TRIG_PORT, TRIG_PIN, GPIO_PIN_SET);
     Delay_us(50);  
    HAL_GPIO_WritePin(TRIG_PORT, TRIG_PIN, GPIO_PIN_RESET);
}



