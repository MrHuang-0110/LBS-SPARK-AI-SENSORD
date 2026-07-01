/**
  ******************************************************************************
  * @file     main.c
  * @author   embedfire
  * @version  V1.0
  * @date     2024
  * @brief    串口中断接收回显实验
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
#include "stdbool.h"
#include "led/bsp_gpio_led.h"
#include "key/bsp_gpio_key.h"
#include "usart/bsp_usart_debug.h" 
#include "stdio.h"
#include "string.h"

#define DEVICE_TOUCH_ID 0xA4
typedef struct
{
  uint8_t  Head;
  uint8_t  sID;
  uint8_t  oID;
  uint16_t length;
  uint8_t  index;
  uint8_t  data[256];
  uint8_t  crc;
  uint8_t  tard;
}_AGREEMENT;

enum
{
  AGREE_MEN_ERROR,
  AGREE_MEN_OK,
};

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
	  frame.data[1] = DEVICE_TOUCH_ID;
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
void uart_send_more(void *data,uint16_t length)
{ 
   HAL_UART_Transmit(&Uart1_Handle, (uint8_t *)data, length, 1000);
}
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
 
    /* KEY 初始化 */
    Bsp_Key_Init();
    /* DEBUG USART 初始化 */
    DEBUG_USART_Config(115200);
    
    uint8_t key;
    while (1)
    {
       // key = Key_Scan(1);
        uint8_t buffer[32];
        uint16_t len = sprintf((char*)buffer, "%d", !HAL_GPIO_ReadPin(Key1_GPIO_PORT, Key1_GPIO_PIN));
				extern void uart_send_more(void *data,uint16_t length);
        MultiUart_SendFrame(uart_send_more, buffer, len, 0xED);
			  HAL_Delay(10);
    }
}


/*********************************************END OF FILE**********************/

