#ifndef __BSP_TIM1_INPUTCAPTURE_H
#define __BSP_TIM1_INPUTCAPTURE_H

/* 包含其他头文件 */
#include "py32f0xx_hal.h"
#include "led/bsp_gpio_led.h"

/* 宏定义 */ 

/* 全局变量声明 */
extern volatile uint32_t ic_rising;
extern volatile uint32_t ic_falling0;
extern volatile uint8_t is_first;
extern volatile uint32_t pulse_width_us;

extern volatile uint8_t echo_done;     // 标志：是否捕获到下降沿
extern volatile uint32_t echo_start_tick;  // 开始等待时间点（ms）

/* 函数声明 */
void Advanced_Timer1_InpuCapture_Init(void);



#endif /* __BSP_TIM1_INPUTCAPTURE_H */

