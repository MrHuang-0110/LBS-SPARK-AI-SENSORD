/**
  ******************************************************************************
  * @file     main.c
  * @author   embedfire
  * @version  V1.0
  * @date     2024
  * @brief    USART接发-接收中断加空闲中断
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
#include "main.h"

#include "led/bsp_gpio_led.h"
#include "key/bsp_gpio_key.h"
#include "usart/bsp_usart_debug.h" 

/**
  * @brief  主函数
  * @param  无
  * @note  	无
  * @retval 无
  */
int main(void)
{
    /* HAL库初始化 */
    HAL_Init();
    /* LED 初始化 */   
    Bsp_Led_Init();
    /* KEY 初始化 */
    Bsp_Key_Init();
    /* DEBUG USART 初始化 */
    DEBUG_USART_Config(115200);
    /* USART 接收数据缓冲区初始化 */
    Rx_Data_Buf_Init(&Rx_Data_Buf);
    
    
    Usart_SendString("欢迎使用野火PY32开发板 !!!\r\n");
	printf("使用空闲中断回显不定长字符串简易演示!!!\r\n\r\n\r\n\r\n");
    
    uint8_t key;
    while (1)
    {
        key = Key_Scan(1);
        if (key == Key1_Dowm)
        {
            printf("按下KEY1\r\n");
        }
        if (key == Key2_Dowm)
        {
            printf("按下KEY2\r\n");
        }
    }
}


/*********************************************END OF FILE**********************/

