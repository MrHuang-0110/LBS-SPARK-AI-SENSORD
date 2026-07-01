/**
  ******************************************************************************
  * @file     bsp_adc_polling.c
  * @author   embedfire
  * @version  V1.0
  * @date     2026-01-04
  * @brief    ADC Polling Mode for Gray Sensor
  *           Simple polling mode without interrupts or DMA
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
#include "adc/bsp_adc_timer_trigger.h"
#include "main.h"
#include "string.h"

/* Global variables */
ADC_HandleTypeDef hadc;
volatile uint16_t adc_raw_value = 0;
volatile uint16_t adc_filtered_value = 0;
volatile uint8_t line_detection_result = 0;
volatile uint8_t line_detection_stable = 0;   /* Stable detection after debouncing */

/* Hysteresis and debounce */
static uint8_t debounce_counter = 0;
static uint8_t current_stable_state = 0;

/* Calibration */
static AdcOperationMode operation_mode = MODE_NORMAL;
static uint16_t calibration_white_value = 0;
static uint16_t calibration_black_value = 0;
static uint8_t calibration_complete = 0;
static uint16_t calibration_samples[CALIBRATION_SAMPLES];
static uint8_t calibration_index = 0;

/* Adaptive threshold */
#define ADAPTIVE_WINDOW_SIZE  20
static uint16_t adaptive_window[ADAPTIVE_WINDOW_SIZE];
static uint8_t adaptive_index = 0;
static uint8_t adaptive_initialized = 0;

/* Filter buffer */
static uint16_t adc_filter_buffer[ADC_FILTER_SAMPLES] = {0};
static uint8_t filter_index = 0;
static uint32_t filter_sum = 0;
static void update_adaptive_threshold(uint16_t new_value);
/* Helper function for median filter */
static uint16_t get_median_value(uint16_t *buffer, uint8_t size)
{
    /* Simple bubble sort for small buffer */
    uint16_t sorted_buffer[ADC_FILTER_SAMPLES];
    memcpy(sorted_buffer, buffer, size * sizeof(uint16_t));

    for (uint8_t i = 0; i < size - 1; i++) {
        for (uint8_t j = 0; j < size - i - 1; j++) {
            if (sorted_buffer[j] > sorted_buffer[j + 1]) {
                uint16_t temp = sorted_buffer[j];
                sorted_buffer[j] = sorted_buffer[j + 1];
                sorted_buffer[j + 1] = temp;
            }
        }
    }

    return sorted_buffer[size / 2];
}

/* Threshold */
static uint16_t line_threshold_high = LINE_DETECTION_THRESHOLD_HIGH;
static uint16_t line_threshold_low = LINE_DETECTION_THRESHOLD_LOW;

/**
  * @brief  Initialize ADC in polling mode
  * @note   Simple software-triggered polling mode
  */
void Bsp_ADC_Init(void)
{
    ADC_ChannelConfTypeDef sConfig = {0};

    /* Enable ADC clock */
    __HAL_RCC_ADC_CLK_ENABLE();

    /* Configure ADC */
    hadc.Instance = ADC1;
    hadc.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV1;
    hadc.Init.Resolution = ADC_RESOLUTION_12B;
    hadc.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc.Init.ScanConvMode = ADC_SCAN_DIRECTION_FORWARD;
    hadc.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
    hadc.Init.LowPowerAutoWait = DISABLE;
    hadc.Init.ContinuousConvMode = DISABLE;           /* Single conversion mode */
    hadc.Init.DiscontinuousConvMode = DISABLE;
    hadc.Init.ExternalTrigConv = ADC_SOFTWARE_START;  /* Software trigger */
    hadc.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;

    hadc.Init.Overrun = ADC_OVR_DATA_OVERWRITTEN;
    hadc.Init.SamplingTimeCommon = ADC_SAMPLETIME_5CYCLES_5;
    if (HAL_ADC_Init(&hadc) != HAL_OK)
    {
        APP_ErrorHandler();
    }

    /* Configure ADC channel */
    sConfig.Channel = ADC_CHANNEL_3;                  /* PA6 */
    sConfig.Rank = ADC_RANK_CHANNEL_NUMBER;
    sConfig.SamplingTime = ADC_SAMPLETIME_5CYCLES_5;
    if (HAL_ADC_ConfigChannel(&hadc, &sConfig) != HAL_OK)
    {
        APP_ErrorHandler();
    }

    /* Perform ADC calibration */
    if (HAL_ADCEx_Calibration_Start(&hadc) != HAL_OK)
    {
        APP_ErrorHandler();
    }
}

/**
  * @brief  Perform single ADC conversion using polling
  * @note   Call this function to trigger ADC conversion and wait for result
  */
void ADC_Polling_Sample(void)
{
    HAL_StatusTypeDef status;

    /* Handle calibration mode */
    if (operation_mode != MODE_NORMAL && !calibration_complete)
    {
        /* Collect calibration samples */
        status = HAL_ADC_Start(&hadc);
        if (status != HAL_OK) {
            return;
        }

        status = HAL_ADC_PollForConversion(&hadc, 100);
        if (status != HAL_OK) {
            HAL_ADC_Stop(&hadc);
            return;
        }

        if (HAL_ADC_GetState(&hadc) & HAL_ADC_STATE_REG_EOC) {
            uint16_t adc_value = HAL_ADC_GetValue(&hadc);
            calibration_samples[calibration_index++] = adc_value;

            if (calibration_index >= CALIBRATION_SAMPLES)
            {
                /* Calculate average */
                uint32_t sum = 0;
                for (int i = 0; i < CALIBRATION_SAMPLES; i++) {
                    sum += calibration_samples[i];
                }
                uint16_t avg_value = sum / CALIBRATION_SAMPLES;

                if (operation_mode == MODE_CALIBRATE_WHITE) {
                    calibration_white_value = avg_value;
                } else if (operation_mode == MODE_CALIBRATE_BLACK) {
                    calibration_black_value = avg_value;
                }

                /* Calculate thresholds with margin */
                if (calibration_white_value > 0 && calibration_black_value > 0) {
                    uint16_t range = calibration_white_value - calibration_black_value;
                    uint16_t margin = (range * CALIBRATION_MARGIN_PERCENT) / 100;

                    line_threshold_high = calibration_white_value - margin;
                    line_threshold_low = calibration_black_value + margin;

                    calibration_complete = 1;
                }

                calibration_index = 0;
                operation_mode = MODE_NORMAL;
            }

            HAL_ADC_Stop(&hadc);
            return;
        }

        HAL_ADC_Stop(&hadc);
        return;
    }

    /* Start ADC conversion */
    status = HAL_ADC_Start(&hadc);
    if (status != HAL_OK) {
        return;
    }

    /* Wait for conversion to complete */
    status = HAL_ADC_PollForConversion(&hadc, 100);  /* 100ms timeout */
    if (status != HAL_OK) {
        HAL_ADC_Stop(&hadc);
        return;
    }

    /* Check if conversion is complete */
    if (HAL_ADC_GetState(&hadc) & HAL_ADC_STATE_REG_EOC) {
        /* Read ADC value */
        adc_raw_value = HAL_ADC_GetValue(&hadc);

        /* Update filter buffer with median filter */
        adc_filter_buffer[filter_index] = adc_raw_value;
        filter_index = (filter_index + 1) % ADC_FILTER_SAMPLES;

        /* Calculate filtered value using median filter */
        adc_filtered_value = get_median_value(adc_filter_buffer, ADC_FILTER_SAMPLES);

        /* Update adaptive thresholds */
        update_adaptive_threshold(adc_filtered_value);

        /* Update line detection with hysteresis */
        if (current_stable_state == 0)  /* Currently white */
        {
            if (adc_filtered_value < line_threshold_low)
            {
                line_detection_result = 1;    /* Potential black line */
            }
            else
            {
                line_detection_result = 0;    /* Still white */
            }
        }
        else  /* Currently black */
        {
            if (adc_filtered_value > line_threshold_high)
            {
                line_detection_result = 0;    /* Potential white surface */
            }
            else
            {
                line_detection_result = 1;    /* Still black */
            }
        }

        /* Debounce logic */
        if (line_detection_result == current_stable_state)
        {
            /* Same state, reset counter */
            debounce_counter = 0;
        }
        else
        {
            /* Different state, increment counter */
            debounce_counter++;
            if (debounce_counter >= DEBOUNCE_COUNT_MAX)
            {
                /* State change confirmed */
                current_stable_state = line_detection_result;
                debounce_counter = 0;
            }
        }

        /* Update stable detection result */
        line_detection_stable = current_stable_state;
    }

    /* Stop ADC */
    HAL_ADC_Stop(&hadc);
}

/**
  * @brief  Get raw ADC value
  * @return Raw ADC value (12-bit)
  */
uint16_t ADC_GetRawValue(void)
{
    return adc_raw_value;
}

/**
  * @brief  Get filtered ADC value
  * @return Filtered ADC value
  */
uint16_t ADC_GetFilteredValue(void)
{
    return adc_filtered_value;
}

/**
  * @brief  Get line detection result based on threshold (with hysteresis)
  * @return 0: white surface, 1: black line
  */
uint8_t ADC_GetLineDetection(void)
{
    return line_detection_result;
}

/**
  * @brief  Get stable line detection result after debouncing
  * @return 0: white surface, 1: black line
  */
uint8_t ADC_GetLineDetectionStable(void)
{
    return line_detection_stable;
}

/**
  * @brief  Update line detection thresholds
  * @param  high_threshold: high threshold value (white to black transition)
  * @param  low_threshold: low threshold value (black to white transition)
  */
void ADC_UpdateThreshold(uint16_t high_threshold, uint16_t low_threshold)
{
    line_threshold_high = high_threshold;
    line_threshold_low = low_threshold;
}

/**
  * @brief  ADC MSP initialization
  */
void HAL_ADC_MspInit(ADC_HandleTypeDef* hadc)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    if(hadc->Instance == ADC1)
    {
        /* Enable GPIO clock */
        __HAL_RCC_GPIOA_CLK_ENABLE();

        /* Configure PA6 as analog input */
        GPIO_InitStruct.Pin = GPIO_PIN_6;
        GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
        GPIO_InitStruct.Pull = GPIO_NOPULL;
        HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    }
}

/**
  * @brief  Set operation mode
  */
void ADC_SetOperationMode(AdcOperationMode mode)
{
    operation_mode = mode;
    calibration_complete = 0;
    calibration_index = 0;
}

/**
  * @brief  Start calibration process
  */
void ADC_StartCalibration(void)
{
    calibration_complete = 0;
    calibration_index = 0;
}

/**
  * @brief  Check if calibration complete
  */
uint8_t ADC_IsCalibrationComplete(void)
{
    return calibration_complete;
}

/**
  * @brief  Get calibration results
  */
void ADC_GetCalibrationResults(uint16_t *white_value, uint16_t *black_value)
{
    if (white_value) *white_value = calibration_white_value;
    if (black_value) *black_value = calibration_black_value;
}

/**
  * @brief  Update adaptive thresholds based on recent data
  */
static void update_adaptive_threshold(uint16_t new_value)
{
    /* Add value to window */
    adaptive_window[adaptive_index] = new_value;
    adaptive_index = (adaptive_index + 1) % ADAPTIVE_WINDOW_SIZE;

    if (!adaptive_initialized && adaptive_index == 0) {
        adaptive_initialized = 1;
    }

    if (adaptive_initialized) {
        /* Find min and max in window */
        uint16_t min_val = adaptive_window[0];
        uint16_t max_val = adaptive_window[0];
        uint32_t sum = adaptive_window[0];

        for (int i = 1; i < ADAPTIVE_WINDOW_SIZE; i++) {
            uint16_t val = adaptive_window[i];
            if (val < min_val) min_val = val;
            if (val > max_val) max_val = val;
            sum += val;
        }

        uint16_t avg_val = sum / ADAPTIVE_WINDOW_SIZE;
        uint16_t range = max_val - min_val;

        /* Only adjust if we have sufficient range */
        if (range > 100) {
            /* Calculate thresholds as percentiles */
            uint16_t margin = range / 4;  /* 25% margin */

            line_threshold_high = avg_val - margin;
            line_threshold_low = avg_val + margin;

            /* Ensure high > low */
            if (line_threshold_high < line_threshold_low) {
                uint16_t temp = line_threshold_high;
                line_threshold_high = line_threshold_low;
                line_threshold_low = temp;
            }

            /* Ensure reasonable values */
            if (line_threshold_high < 100) line_threshold_high = 100;
            if (line_threshold_low > 4000) line_threshold_low = 4000;
        }
    }
}

/**
  * @brief  Get ADC statistics (min, max, avg)
  */
void ADC_GetStatistics(uint16_t *min_val, uint16_t *max_val, uint16_t *avg_val)
{
    if (min_val) *min_val = 0;
    if (max_val) *max_val = 0;
    if (avg_val) *avg_val = 0;

    /* Simple implementation - could be enhanced to track statistics */
    if (min_val) *min_val = adc_filtered_value;
    if (max_val) *max_val = adc_filtered_value;
    if (avg_val) *avg_val = adc_filtered_value;
}

/**
  * @brief  Backward compatibility wrapper
  */
void Bsp_ADC_TimerTrigger_Init(void)
{
    Bsp_ADC_Init();
}