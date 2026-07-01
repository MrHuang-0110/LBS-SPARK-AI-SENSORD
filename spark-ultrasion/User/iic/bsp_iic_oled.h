#ifndef __BSP_IIC_OLED_H
#define __BSP_IIC_OLED_H

/* 包含其他头文件 */
#include "py32f0xx_hal.h"

 
/* 宏定义 */
#define I2C_ADDRESS      0x78               /* Local address 0xA0 */
#define I2C_SPEEDCLOCK   400000             /* Communication speed 100K */
#define I2C_DUTYCYCLE    I2C_DUTYCYCLE_16_9 /* Duty cycle */



/* 全局变量声明 */


/* 函数声明 */
void Bsp_IIC_Init(void);



#endif /* __BSP_IIC_OLED_H */

