/**
  ******************************************************************************
  * @file     bsp_tim1_inputcapture.c
  * @author   embedfire
  * @version  V1.0
  * @date     2024
  * @brief    TIM1 输入捕获模式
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
#include "tim1/bsp_tim1_inputcapture.h"



TIM_HandleTypeDef    TimHandle;
TIM_IC_InitTypeDef   sICConfig;
      



/**
 * @brief       高级定时器TIM1输入捕获模式初始化函数
 * @note
 *              高级定时器的时钟来自APB1, 而PCLK1 = 24Mhz, 我们设置PPRE1不分频, 因此
 *              高级定时器时钟 = 24Mhz
 *              定时器溢出时间计算方法: Tout = ((arr + 1) * (psc + 1)) / Ft us.
 *              Ft=定时器工作频率,单位:Mhz
 *
 * @retval      无
 */
void Advanced_Timer1_InpuCapture_Init(void)
{
    /* TIM1 */
    TimHandle.Instance = TIM1;    
    /* 自动重装值 = 8000 - 1 */    
    TimHandle.Init.Period            = 8000 - 1;
    /* 时钟预分频数 = 3000 - 1 */    
    TimHandle.Init.Prescaler         = 3000 - 1;
    /* 时钟分频 = 0 */    
    TimHandle.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;  
    /* 向上计数模式 */    
    TimHandle.Init.CounterMode       = TIM_COUNTERMODE_UP; 
    /* 重复计数寄存器 = 0 */    
    TimHandle.Init.RepetitionCounter = 1 - 1;        
    /* 自动重新加载寄存器未被缓冲 */    
    TimHandle.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;    
    HAL_TIM_Base_Init(&TimHandle);
    
    /* 选择TI1通道上活动过渡的边缘:上升边缘 */
    sICConfig.ICPolarity  = TIM_ICPOLARITY_RISING;                               
    /* 选择活动输入:IC1 = TI1FP1 */
    sICConfig.ICSelection = TIM_ICSELECTION_DIRECTTI;                             
    /* 配置输入捕获分频因子: 不分频 */
    sICConfig.ICPrescaler = TIM_ICPSC_DIV1;                                      
    /* 配置输入过滤持续时间:不需要过滤 */
    sICConfig.ICFilter    = 0;                                                    
    /* 配置通道1的输入捕获 */
    HAL_TIM_IC_ConfigChannel(&TimHandle, &sICConfig, TIM_CHANNEL_1);
    
    /* 在中断模式下启动输入捕获 */
    HAL_TIM_IC_Start_IT(&TimHandle, TIM_CHANNEL_1);                   
                    
}



/**
  * @brief  TIM1 MSP回调函数函数
  * @param  无
  * @note  	无
  * @retval 无
  */
void HAL_TIM_Base_MspInit(TIM_HandleTypeDef *htim)
{
    GPIO_InitTypeDef   GPIO_InitStruct;
    
    
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_TIM1_CLK_ENABLE();                                /* Enable TIM1 Clock */
    
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Pin = GPIO_PIN_0;
    GPIO_InitStruct.Alternate = GPIO_AF2_TIM1;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    
    /* 中断优先级配置 */
    HAL_NVIC_SetPriority(TIM1_CC_IRQn, 3, 0);                   
    HAL_NVIC_EnableIRQ(TIM1_CC_IRQn);                       
}




/**
  * @brief  TIM IC捕获回调
  * @param  None
  * @retval None
  */
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
  /* LED 翻转 */
  LED4_TOGGLE();
}




