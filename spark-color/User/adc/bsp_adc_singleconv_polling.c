/**
  ******************************************************************************
  * @file     bsp_adc_singleconv.c
  * @author   embedfire
  * @version  V1.0
  * @date     2024
  * @brief    adcת��
  ******************************************************************************
  * @attention
  *
  * ʵ��ƽ̨��Ұ�� ebf_py32f002b PY32������ 
  * ��̳      ��http://www.firebbs.cn
  * ����      ��https://embedfire.com/
  * �Ա�      ��https://yehuosm.tmall.com/
  *
  ******************************************************************************
  */
#include "adc/bsp_adc_singleconv_polling.h"




ADC_HandleTypeDef             hadc;

__IO uint16_t             aADCxConvertedData;


/**
  * @brief  adc�¶ȴ�������ʼ��
  * @param  ��
  * @note  	��
  * @retval ��
  */
void Bsp_ADC_SingleConv_Polling_Init(void)
{
    ADC_ChannelConfTypeDef        sConfig;
    
    __HAL_RCC_ADC_CLK_ENABLE();                                                /* ʹ�� ADC ʱ�� */

    hadc.Instance = ADC1;
    
    hadc.Init.ClockPrescaler        = ADC_CLOCK_SYNC_PCLK_DIV1;                
    hadc.Init.Resolution            = ADC_RESOLUTION_12B;                      
    hadc.Init.DataAlign             = ADC_DATAALIGN_RIGHT;                     
    hadc.Init.ScanConvMode          = ADC_SCAN_DIRECTION_FORWARD;              
    hadc.Init.EOCSelection          = ADC_EOC_SINGLE_CONV;                      
    hadc.Init.LowPowerAutoWait      = DISABLE;                                 
    hadc.Init.ContinuousConvMode    = DISABLE;                                 
    hadc.Init.DiscontinuousConvMode = DISABLE;                                 
    hadc.Init.ExternalTrigConv      = ADC_SOFTWARE_START;                      
    hadc.Init.ExternalTrigConvEdge  = ADC_EXTERNALTRIGCONVEDGE_NONE;            
    hadc.Init.Overrun               = ADC_OVR_DATA_OVERWRITTEN;               
    hadc.Init.SamplingTimeCommon    = ADC_SAMPLETIME_5CYCLES_5;               
    HAL_ADC_Init(&hadc);
    
    sConfig.Rank         = ADC_RANK_CHANNEL_NUMBER;                             
    sConfig.Channel      = ADC_CHANNEL_3;                                      
    HAL_ADC_ConfigChannel(&hadc, &sConfig);
    
    /* 执行ADC校准 */
    if (HAL_ADCEx_Calibration_Start(&hadc) != HAL_OK) {
        /* 校准失败，可以在此添加错误处理 */
        /* 例如：点亮LED表示错误 */
			 while(1);
    }

    /* 等待ADC稳定 */
    HAL_Delay(10);
}




