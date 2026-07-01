/**
  ******************************************************************************
  * @file     bsp_adc_singleconv.c
  * @author   embedfire
  * @version  V1.0
  * @date     2024
  * @brief    定时器触发adc转换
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
#include "adc/bsp_adc_singleconv_it.h"




ADC_HandleTypeDef             hadc;


//__IO uint8_t             AdcValue;
//__IO uint8_t             AdcReady = 0;
TIM_HandleTypeDef             TimHandle;
TIM_MasterConfigTypeDef       sMasterConfig;


/**
  * @brief  adc初始化
  * @param  无
  * @note  	无
  * @retval 无
  */
void Bsp_ADC_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitStruct.Pin  = GPIO_PIN_6;         // PA6 = ADC_CHANNEL_3
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;   // 必须模拟模式
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);   
}



void Bsp_ADC_Init(void)
{
    Bsp_ADC_GPIO_Init();
    
    
    ADC_ChannelConfTypeDef        sConfig;
    
    /* 使能 ADC 时钟 */
    __HAL_RCC_ADC_CLK_ENABLE();                                                

    hadc.Instance = ADC1;
    /* 配置ADC时钟分频 */
    hadc.Init.ClockPrescaler        = ADC_CLOCK_SYNC_PCLK_DIV32;               
    /* 配置采样为8位 */
    hadc.Init.Resolution            = ADC_RESOLUTION_8B;                     
    /* 数据右对齐 */
    hadc.Init.DataAlign             = ADC_DATAALIGN_RIGHT;                     
    /* 顺序扫描模式 */
    hadc.Init.ScanConvMode          = ADC_SCAN_DIRECTION_FORWARD;              
    /* 单次转换 */
    hadc.Init.EOCSelection          = ADC_EOC_SINGLE_CONV;                     
    /* 单次转换 */
    hadc.Init.LowPowerAutoWait      = DISABLE;                                 
    /* 禁用自动延迟转换 */
    hadc.Init.ContinuousConvMode    = DISABLE;                                 
    /* 禁用连续转换模式 */
    hadc.Init.DiscontinuousConvMode = DISABLE;                                 
    /* 禁用不连续模式 */
    hadc.Init.ExternalTrigConv      = ADC_SOFTWARE_START; // 软件触发            
    /* 外部触发转换 */
    hadc.Init.ExternalTrigConvEdge  = ADC_EXTERNALTRIGCONVEDGE_NONE; // 不使用外部边沿触发         
    /* 上升沿触发 */
    hadc.Init.Overrun               = ADC_OVR_DATA_OVERWRITTEN;                
    /* 在溢出的情况下，DR寄存器被最后一次转换结果覆盖 */
    hadc.Init.SamplingTimeCommon    = ADC_SAMPLETIME_41CYCLES_5;               
    /* 通道采样时间为41.5 ADC时钟周期 */
    HAL_ADC_Init(&hadc);
    
    sConfig.Rank         = ADC_RANK_CHANNEL_NUMBER;                             
    sConfig.Channel      = ADC_CHANNEL_3;                                      
    HAL_ADC_ConfigChannel(&hadc, &sConfig);
      
    HAL_ADCEx_Calibration_Start(&hadc);
}



/**
  * @brief  TIM触发源配置
  * @param  None
  * @retval None
  */
void APP_TimConfig(void)
{
    /* 使能 TIM1 时钟 */
    __HAL_RCC_TIM1_CLK_ENABLE(); 
    
    TimHandle.Instance = TIM1;                                          /* TIM1 */
    TimHandle.Init.Period            = 24000 - 1;                       /* Period = 24000 - 1 */
    TimHandle.Init.Prescaler         = 10 - 1;                        /* Prescaler = 1000 - 1 */
    TimHandle.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;          /* ClockDivision = 0 */
    TimHandle.Init.CounterMode       = TIM_COUNTERMODE_UP;              /* 向上计数 */
    TimHandle.Init.RepetitionCounter = 0;                               /* 重复计数器为0 */
    TimHandle.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;  /* 关闭自动加载寄存器 */
    HAL_TIM_Base_Init(&TimHandle);
    
    /* 定时器触发配置 */
    sMasterConfig.MasterOutputTrigger = TIM_TRGO_UPDATE;                
    sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;        
    HAL_TIMEx_MasterConfigSynchronization(&TimHandle, &sMasterConfig);  /* 配置TIM */
      
    HAL_TIM_Base_Start(&TimHandle);
}


/**
  * @brief  ADC转换完成中断回调服务函数
  * @param  None
  * @retval None
  */


void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
//  aADCxConvertedData = hadc->Instance->DR;
//  printf("ADC Channel4: %d\r\n", aADCxConvertedData); 
      
//    AdcValue = hadc->Instance->DR;
//    AdcReady = 1;
//  
}

/**
  * @brief 这个函数处理TIM1中断。
  */
void TIM1_CC_IRQHandler(void)
{
  HAL_TIM_IRQHandler(&TimHandle);
}
