/**
  ******************************************************************************
  * @file     bsp_tim1_oc_toggle.c
  * @author   embedfire
  * @version  V1.0
  * @date     2024
  * @brief    TIM14 输出比较模式,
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
#include "tim1/bsp_tim1_oc_toggle.h"



TIM_HandleTypeDef    TimHandle;
TIM_OC_InitTypeDef   sConfig;
      



/**
 * @brief       高级定时器TIM1输出比较模式初始化函数
 * @note
 *              高级定时器的时钟来自APB1, 而PCLK1 = 24Mhz, 我们设置PPRE1不分频, 因此
 *              高级定时器时钟 = 24Mhz
 *              定时器溢出时间计算方法: Tout = ((arr + 1) * (psc + 1)) / Ft us.
 *              Ft=定时器工作频率,单位:Mhz
 *
 * @param       Prescaler: 	    时钟预分频数
 * @param       Period: 		自动重装值
 * @retval      无
 */
void Timer14_OC_Toggle_Init(void)
{
    /* TIM1 */
    TimHandle.Instance = TIM14;    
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

    /* 设置输出比较模式:TOGGLE */
    sConfig.OCMode       = TIM_OCMODE_TOGGLE;   
    /* OC 极性高 */
    sConfig.OCPolarity   = TIM_OCPOLARITY_HIGH;
    /* 禁用OC快速模式 */
    sConfig.OCFastMode   = TIM_OCFAST_DISABLE; 
    /* OCN极性高 */
    sConfig.OCNPolarity  = TIM_OCNPOLARITY_HIGH; 
    /* OCN空闲状态复位 */
    sConfig.OCNIdleState = TIM_OCNIDLESTATE_RESET; 
    /* OC空闲状态复位 */
    sConfig.OCIdleState  = TIM_OCIDLESTATE_RESET;                                   
    /* OC1 value 2000 */
    sConfig.Pulse = 2000;                                                           
    
    /* OC1通道配置 */
    HAL_TIM_OC_ConfigChannel(&TimHandle, &sConfig, TIM_CHANNEL_1);              
    /* TIM OC1 Start */  
    HAL_TIM_OC_Start(&TimHandle, TIM_CHANNEL_1);                                                               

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
    
    __HAL_RCC_GPIOB_CLK_ENABLE();                             
    __HAL_RCC_TIM14_CLK_ENABLE();                              

    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Pin = GPIO_PIN_5;
    GPIO_InitStruct.Alternate = GPIO_AF5_TIM14;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
                        
}









