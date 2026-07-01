/**
  ******************************************************************************
  * @file     main.c
  * @author   embedfire
  * @version  V1.0
  * @date     2024
  * @brief    ADC_SingleConversion_TriggerTimer_IT
  ******************************************************************************

  ******************************************************************************
  */
#include "main.h"
#include "adc/bsp_adc_singleconv_it.h"
#include "usart/bsp_usart_debug.h" 
#include "led/bsp_gpio_led.h"
#include "tim1/bsp_tim1_inputcapture.h"
#include "stdbool.h"
#include <stdio.h>
#include "bsp_systick_delay.h"
extern volatile uint32_t ic_rising;
extern volatile uint32_t ic_falling0;
extern volatile uint8_t is_first;
extern volatile uint32_t pulse_width_us;

extern volatile uint8_t echo_done;     // 标志：是否捕获到下降沿
extern volatile uint32_t echo_start_tick;  // 开始等待时间点（ms）
typedef struct
{
  uint8_t  Head;
  uint8_t  sID;
  uint8_t  oID;
  uint16_t length;
  uint8_t  index;
  uint8_t  data[16];
  uint8_t  crc;
  uint8_t  tard;
}_AGREEMENT;

enum
{
  AGREE_MEN_ERROR,
  AGREE_MEN_OK,
};
#define DEVICE_ULTRASION_ID 0xA3
#define FRAME_HEADER    0x5A
#define SRC_ID          0x97
#define DEST_ID         0x98
#define FRAME_FOOTER    0xA5
#define MAX_FRAME_SIZE  300  
#define MIN_FRAME_SIZE  8     

typedef enum {
    STATE_IDLE,         
    STATE_HEADER,       
    STATE_SRC_ID,       
    STATE_DEST_ID,       
    STATE_LENGTH,       
    STATE_TYPE,          
    STATE_DATA,          
    STATE_CHECKSUM,      
    STATE_FOOTER        
} ParserState;
typedef struct {
    ParserState state;               
    uint8_t *buffer; 
    uint16_t index;                
    uint16_t expected_length;     
	  uint16_t data_bytes_received;
    uint8_t calc_checksum;       
    uint8_t frame_type;          
    bool frame_valid;           
} FrameParser;
 
static uint8_t calculate_checksum(const uint8_t *data, size_t length) {
    uint32_t checksum = 0;
    for (size_t i = 0; i < length; i++) {
        checksum += data[i];
    }
    return checksum&0xFF;
}

static uint8_t dataAgreeAnalys(_AGREEMENT *_agreement_,uint8_t *data,uint16_t length)
{ 
  if(data[0] != 0x5A && data[length - 1] != 0xA5)
   	  return AGREE_MEN_ERROR;

   if(length <8)
		  return AGREE_MEN_ERROR;

	 static uint8_t _mycrc_;
   _mycrc_ = calculate_checksum((const uint8_t *)data,length - 2);

   if(_mycrc_!=data[length - 2])
	 {
	    return AGREE_MEN_ERROR;
	 }
   else
   {
		 memset(_agreement_->data,0,256);
     _agreement_->Head = data[0];
	   _agreement_->sID = data[1];
	   _agreement_->oID = data[2];
	   _agreement_->length = data[3];
     _agreement_->index = data[4];

     memcpy(_agreement_->data,data+5,data[3]);

	   _agreement_->crc = data[length - 2];
	   _agreement_->tard = data[length - 1];
	  return AGREE_MEN_OK;
   }
}
 static void MultiUart_SendFrame(void (*transerf_data)(void*,uint16_t),
															 uint8_t *data,
															 uint16_t len,
															 uint8_t index)
{
    if(transerf_data == NULL)return;
	
    _AGREEMENT frame;
    
    memset(frame.data,0,sizeof(frame.data));
	
    frame.length = len+7;
	
	  frame.data[0] = 0x5A;
	  frame.data[1] = DEVICE_ULTRASION_ID;
	  frame.data[2] = 0x97;
	  frame.data[3] = len;
	  frame.data[4] = index;
	
	  for(uint16_t i = 0;i<len;i++)
	 { 
	   frame.data[5+i] = data[i];
	 }
	 
	 uint32_t checksum = 0;
	 for (uint16_t i = 0; i < frame.length - 2; i++) {
		checksum += frame.data[i];
   }	
	 
	 frame.data[len + 5] = checksum&0xFF;
	 frame.data[len + 6] = 0xA5;	
	
   transerf_data((void *)frame.data,frame.length);
}
static void uart_send_more(void *data,uint16_t length)
{ 
   HAL_UART_Transmit(&Uart1_Handle, (uint8_t *)data, length, 1000);
}

void Send_Distance(uint32_t dist,uint32_t dt)
{
    uint8_t buffer[32];
    uint16_t len = sprintf((char*)buffer, "%d/%d", dist,dt);
    MultiUart_SendFrame(uart_send_more, buffer, len, 0xED);
}
#define MEDIAN_WINDOW 3
static uint16_t median_buf[MEDIAN_WINDOW] = {0};
static uint8_t median_idx = 0;

uint16_t median_filter(uint16_t new_val) {
    median_buf[median_idx] = new_val;
    median_idx = (median_idx + 1) % MEDIAN_WINDOW;

    uint16_t sorted[MEDIAN_WINDOW];
    memcpy(sorted, median_buf, sizeof(sorted));
    // 插入排序
    for (int i = 1; i < MEDIAN_WINDOW; i++) {
        uint16_t key = sorted[i];
        int j = i - 1;
        while (j >= 0 && sorted[j] > key) {
            sorted[j + 1] = sorted[j];
            j--;
        }
        sorted[j + 1] = key;
    }
    return sorted[MEDIAN_WINDOW / 2];
}
/**
  * @brief  主函数
  * @param  无
  * @note  	无
  * @retval 无
  */


int main(void)
{               
  	/*          d            */        
    static uint32_t last_us;	
    uint8_t out_data[10]={0xAA,0xBB,3,0,0,0,0,0,0,0};
    uint8_t distance_cm;    
    
    HAL_Init();  
    DEBUG_USART_Config(115200);
 
    Trigger_Init();
    Advanced_Timer1_InpuCapture_Init();

    /* USART 接收数据缓冲区初始化 */
    Rx_Data_Buf_Init(&Rx_Data_Buf);
    HAL_Delay(100);

    while (1)
    {       
        // 记录开始时间（ms）
        echo_start_tick = HAL_GetTick();
        echo_done = 0;
      //  pulse_width_us = 0;
            
        Trigger_Send();

        // 等待最大 30ms（对应约5m距离，CS100A最大一般3m以内）
        while(!echo_done)
        {
            if((HAL_GetTick() - echo_start_tick) > 70)
            {
                // 超时，无回波
               // pulse_width_us = 0;
                break;
            }
        }

        /* 计算距离 */
         if (pulse_width_us == 0)
         {
             distance_cm = 255;
         }
         else
        {
					 // if(pulse_width_us > 30000) 
						//{ 
						//   pulse_width_us = last_us;
						//}
            float d = pulse_width_us * 0.01715f;   // 浮点计算
            int di = (int)(d + 0.5f);              // 四舍五入成整数

            if (di > 255) di = 255;                // 饱和
            if (di < 0)   di = 0;
            
            distance_cm = (uint8_t)di;
					  distance_cm = median_filter(distance_cm);
            last_us = pulse_width_us;
       }
         Send_Distance(distance_cm,pulse_width_us);
        /* 避免连发串扰，50 ms 推荐值 */
        Delay_ms(50);
    }   

}
    



/*********************************************END OF FILE**********************/

