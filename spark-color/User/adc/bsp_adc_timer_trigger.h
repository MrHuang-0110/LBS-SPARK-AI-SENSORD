#ifndef __BSP_ADC_TIMER_TRIGGER_H
#define __BSP_ADC_TIMER_TRIGGER_H

/* Includes */
#include "py32f0xx_hal.h"

/* Global variables */
extern ADC_HandleTypeDef hadc;

extern volatile uint16_t adc_raw_value;          /* Raw ADC value */
extern volatile uint16_t adc_filtered_value;     /* Filtered ADC value (median filtered) */
extern volatile uint8_t line_detection_result;   /* 0: white, 1: black line */
extern volatile uint8_t line_detection_stable;   /* Stable detection after debouncing */

/* Filter settings */
#define ADC_FILTER_SAMPLES          7      /* Number of samples for median filter (must be odd) */

/* Hysteresis threshold settings */
#define LINE_DETECTION_THRESHOLD_HIGH    600   /* High threshold: below this = black line */
#define LINE_DETECTION_THRESHOLD_LOW     400   /* Low threshold: above this = white surface */
/* Note: Hysteresis works as:
   - If currently white (above HIGH threshold) -> switch to black only when below LOW threshold
   - If currently black (below LOW threshold) -> switch to white only when above HIGH threshold
   This prevents rapid switching at boundary */

/* Debounce settings */
#define DEBOUNCE_COUNT_MAX          3      /* Number of consistent readings required for state change */

/* Dynamic calibration settings */
#define CALIBRATION_SAMPLES         20     /* Number of samples for calibration */
#define CALIBRATION_MARGIN_PERCENT  20     /* Margin percentage for threshold calculation */

/* Operation modes */
typedef enum {
    MODE_NORMAL = 0,      /* Normal line detection mode */
    MODE_CALIBRATE_WHITE, /* Calibration mode: sample white surface */
    MODE_CALIBRATE_BLACK  /* Calibration mode: sample black line */
} AdcOperationMode;

/* Function prototypes */
void Bsp_ADC_Init(void);                    /* Initialize ADC in polling mode */
void Bsp_ADC_TimerTrigger_Init(void);       /* Backward compatibility - same as Bsp_ADC_Init */
void ADC_Polling_Sample(void);              /* Manually trigger ADC conversion and wait */
uint16_t ADC_GetRawValue(void);             /* Get raw ADC value */
uint16_t ADC_GetFilteredValue(void);        /* Get filtered ADC value */
uint8_t ADC_GetLineDetection(void);         /* Get line detection result (with hysteresis) */
uint8_t ADC_GetLineDetectionStable(void);   /* Get debounced stable detection result */
void ADC_UpdateThreshold(uint16_t high_threshold, uint16_t low_threshold); /* Update thresholds */

/* How to use the improved line detection:
 * 1. Default thresholds: HIGH=600, LOW=400 (ADC value < 400 = black, > 600 = white)
 * 2. Hysteresis: Prevents rapid switching at boundary
 * 3. Debouncing: Requires 3 consistent readings for state change
 * 4. Adaptive thresholds: Automatically adjusts based on recent data
 * 5. Calibration: Use ADC_SetOperationMode() to calibrate white/black surfaces
 */

/* Advanced functions */
void ADC_SetOperationMode(AdcOperationMode mode); /* Set operation mode */
void ADC_StartCalibration(void);             /* Start calibration process */
uint8_t ADC_IsCalibrationComplete(void);     /* Check if calibration complete */
void ADC_GetCalibrationResults(uint16_t *white_value, uint16_t *black_value); /* Get calibration results */

/* Debug functions */
void ADC_GetStatistics(uint16_t *min_val, uint16_t *max_val, uint16_t *avg_val); /* Get min/max/avg */

#endif /* __BSP_ADC_TIMER_TRIGGER_H */