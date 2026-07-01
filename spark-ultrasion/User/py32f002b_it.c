/**
  ******************************************************************************
  * @file    py32f002b_it.c
  * @author  MCU Application Team
  * @brief   Interrupt Service Routines.
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) Puya Semiconductor Co.
  * All rights reserved.</center></h2>
  *
  * <h2><center>&copy; Copyright (c) 2016 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "py32f002b_it.h"
#include "adc/bsp_adc_singleconv_it.h"
#include "led/bsp_gpio_led.h"

extern __IO uint8_t ConnectFlag;
__IO uint16_t ConnectCount_ms = 0;   // 断连超时计数
/* Private includes ----------------------------------------------------------*/
/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
/* Private user code ---------------------------------------------------------*/
/* External variables --------------------------------------------------------*/

/******************************************************************************/
/*          Cortex-M0+ Processor Interruption and Exception Handlers          */
/******************************************************************************/
/**
  * @brief This function handles Non maskable interrupt.
  */
void NMI_Handler(void)
{
}

/**
  * @brief This function handles Hard fault interrupt.
  */
void HardFault_Handler(void)
{
  while (1)
  {
  }
}

/**
  * @brief This function handles System service call via SWI instruction.
  */
void SVC_Handler(void)
{
}

/**
  * @brief This function handles Pendable request for system service.
  */
void PendSV_Handler(void)
{
}

/**
  * @brief This function handles System tick timer.
  */
void SysTick_Handler(void)
{
  HAL_IncTick();
//  ConnectCount_ms ++;
//  if (ConnectCount_ms > 1200)    //超时计时
//  {
//    ConnectFlag = 0;
//    ConnectCount_ms = 0;  
//  } 
}

/******************************************************************************/
/* PY32F002B Peripheral Interrupt Handlers                                     */
/* Add here the Interrupt Handlers for the used peripherals.                  */
/* For the available peripheral interrupt handler names,                      */
/* please refer to the startup file.                                          */
/******************************************************************************/
/**
  * @brief  ADC中断公共处理函数.
  * @param  None
  * @retval None
  */
//void ADC_COMP_IRQHandler(void)
//{
//  HAL_ADC_IRQHandler(&hadc);
//}



/******************************************************************************/
/* PY32F002B Peripheral Interrupt Handlers                                     */
/* Add here the Interrupt Handlers for the used peripherals.                  */
/* For the available peripheral interrupt handler names,                      */
/* please refer to the startup file.                                          */
/******************************************************************************/
/**
  * @brief  串口中断公共服务函数
  * @param  无
  * @retval 无
  */
void  USART1_IRQHandler(void)
{
    /* 接收寄存器非空（读数据准备好） */
	if(__HAL_UART_GET_FLAG(&Uart1_Handle, UART_FLAG_RXNE))
	{
		Rx_Data_Buf.data[Rx_Data_Buf.Index++] = READ_REG(Uart1_Handle.Instance->DR);
        if(Rx_Data_Buf.Index==Rx_Data_Buf_Size)
        {
            Rx_Data_Buf.Index = 0;
        }
	}
    /* 空闲中断 */
    if(__HAL_UART_GET_FLAG(&Uart1_Handle, UART_FLAG_IDLE))
	{
        __HAL_UART_CLEAR_IDLEFLAG(&Uart1_Handle);
//        printf("Index:%d\r\nRx_Data:%s\r\n",Rx_Data_Buf.Index,Rx_Data_Buf.data);
//        if (Rx_Data_Buf.data[0] == 0xAA && Rx_Data_Buf.data[1] == 0xBB && Rx_Data_Buf.data[3] == 0xDD)
//        {
//           if(Rx_Data_Buf.data[2] == 1)              //主机连接后心跳信号
//           {
//             ConnectFlag =1;
//             ConnectCount_ms = 0;                    // 重置超时
//           }
//           else if (Rx_Data_Buf.data[2] == 0xEF)     //主机重连信号
//           {
//             ConnectFlag =0;
//           }                               
//        }
//        
        Rx_Data_Buf.Index = 0;
        memset(Rx_Data_Buf.data,0,Rx_Data_Buf_Size);
	}
    
}



/**
  * @brief 这个函数处理TIM1中断。
  */
extern TIM_HandleTypeDef    TimHandle;

void TIM1_CC_IRQHandler(void)
{
  HAL_TIM_IRQHandler(&TimHandle);
}

/************************ (C) COPYRIGHT Puya *****END OF FILE******************/
