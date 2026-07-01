/**
  ******************************************************************************
  * @file     main.c
  * @author   embedfire
  * @version  V1.0
  * @date     2024
  * @brief    ADC_SingleConversion_TriggerSW_Polling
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
#include "main.h"
#include "led/bsp_gpio_led.h"
#include "adc/bsp_adc_timer_trigger.h"
#include "systick/bsp_systick_delay.h"
#include "stdbool.h"
#include "string.h"
#include "led/bsp_gpio_led.h"

#define DEV_ID_COLOR          0xA2

/* 灰度传感器配置 - 白光LED版本 */
#define SAMPLE_COUNT          5      /* 每个LED采样次数 */
#define LED_STABLE_DELAY_MS   10     /* LED点亮后稳定延时(ms) */
#define AMBIENT_SAMPLE_COUNT  5      /* 环境光采样次数 */

/* 简单单通道灰度采集配置 */
#define SIMPLE_GRAY             1     /* 使用简单灰度算法（1启用，0禁用） */
#define GRAY_SAMPLE_NUM         5     /* 灰度采样次数 */
#define GRAY_THRESHOLD          1000  /* 黑白阈值，需根据实际调整 */
#define USE_AMBIENT_COMP        1     /* 是否使用环境光补偿 */

/* 灰度计算方法选择 */
#define GRAY_CALC_ALL_LED      0     /* 使用所有LED同时点亮的值（默认） */
#define GRAY_CALC_AVG          1     /* 使用三个LED的平均值 */
#define GRAY_CALC_MAX          2     /* 使用三个LED的最大值 */
#define GRAY_CALC_METHOD       GRAY_CALC_ALL_LED

/* LED枚举 - 三个白光LED */
typedef enum {
    LED_NONE = 0,   /* 无LED点亮 */
    LED_WHITE1,     /* 白光LED1 (LED2) */
    LED_WHITE2,     /* 白光LED2 (LED3) */
    LED_WHITE3,     /* 白光LED3 (LED4) */
    LED_ALL         /* 所有LED同时点亮 */
} LedColor;

/* 灰度传感器数据结构 - 白光LED版本 */
typedef struct {
    uint16_t ambient;    /* 环境光值 */
    uint16_t white1;     /* LED1点亮时的反射值 */
    uint16_t white2;     /* LED2点亮时的反射值 */
    uint16_t white3;     /* LED3点亮时的反射值 */
    uint16_t white_all;  /* 所有LED点亮时的反射值 */
    uint16_t gray;       /* 计算得到的灰度值 */
} GraySensorData;

/* 函数原型 */
static void set_led(LedColor led);
static uint16_t read_adc_value(void);
static uint16_t sample_adc_with_led(LedColor led);
static void sample_gray_sensor(GraySensorData *data);
static void calculate_gray_value(GraySensorData *data);
static void send_gray_data(GraySensorData *data);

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
#define MAX_FRAME_SIZE  300  // ���֡����
#define MIN_FRAME_SIZE  8    // ��С֡���� (ͷ+Դ+Ŀ��+����+����+У��+β)

typedef enum {
    STATE_IDLE,         // ����״̬
    STATE_HEADER,       // ����֡ͷ
    STATE_SRC_ID,       // ����ԴID
    STATE_DEST_ID,      // ����Ŀ��ID
    STATE_LENGTH,       // ���ճ���
    STATE_TYPE,         // ��������
    STATE_DATA,         // ��������
    STATE_CHECKSUM,     // ����У���
    STATE_FOOTER        // ����֡β
} ParserState;

typedef struct {
    ParserState state;              // ��ǰ����״̬
    uint8_t *buffer; // ֡������
    uint16_t index;                // ��ǰд��λ��
    uint16_t expected_length;     // Ԥ�����ݳ���
	  uint16_t data_bytes_received;
    uint8_t calc_checksum;       // �����У���
    uint8_t frame_type;          // ֡����
    bool frame_valid;            // ֡��Ч��־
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
	  frame.data[1] = DEV_ID_COLOR;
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

 void APP_ErrorHandler(void)
 { 
   while(1);
 }
/**
  * @brief  ������
  * @param  ��
  * @note  	��
  * @retval ��
  */
int main(void)
{
    /* HAL���ʼ�� */
    HAL_Init();
    extern void DEBUG_USART_Config(uint32_t BaudRate);
    DEBUG_USART_Config(115200);
    
    Bsp_ADC_TimerTrigger_Init();
	  Bsp_Led_Init();
    /* Turn on all white LEDs for gray sensor illumination */
    LED2(LED_ON);
	  LED3(LED_ON);
	  LED4(LED_ON);

  
    while (1)
    {
        /* Perform ADC sampling (polling mode) */
        ADC_Polling_Sample();

        /* Get filtered ADC value and line detection result */
        uint16_t filtered_adc = ADC_GetFilteredValue();
        uint8_t line_state = ADC_GetLineDetectionStable();  /* Use stable debounced result */

        /* Send data via serial port (optional) */
        uint8_t buffer[32];
        uint16_t len = sprintf((char*)buffer, "%d,%d", filtered_adc, line_state);
				extern void uart_send_more(void *data,uint16_t length);
        MultiUart_SendFrame(uart_send_more, buffer, len, 0xED);

        /* Small delay to control sampling rate and avoid flooding serial port */
       // HAL_Delay(10);  /* ~100Hz sampling rate */
 
    }
}


/* ========================= 灰度传感器函数实现 ========================= */

/**
 * @brief 设置LED状态
 * @param led 要点亮的LED模式
 */
static void set_led(LedColor led)
{
    /* 先关闭所有LED */
    LED2(LED_OFF);
    LED3(LED_OFF);
    LED4(LED_OFF);

    /* 根据选择点亮对应LED */
    switch(led) {
        case LED_NONE:
            /* 全部关闭 */
            break;
        case LED_WHITE1:
            LED2(LED_ON);   /* 点亮白光LED1 (LED2) */
            break;
        case LED_WHITE2:
            LED3(LED_ON);   /* 点亮白光LED2 (LED3) */
            break;
        case LED_WHITE3:
            LED4(LED_ON);   /* 点亮白光LED3 (LED4) */
            break;
        case LED_ALL:
            LED2(LED_ON);   /* 点亮所有白光LED */
            LED3(LED_ON);
            LED4(LED_ON);
            break;
        default:
            break;
    }
}

/**
 * @brief 读取ADC值（单次采样）
 * @return ADC转换值，如果失败返回0xFFFF
 */
static uint16_t read_adc_value(void)
{
    HAL_StatusTypeDef status;

    /* 启动ADC转换 */
    status = HAL_ADC_Start(&hadc);
    if (status != HAL_OK) {
        /* 可以在此添加调试输出 */
        return 0xFFFF;
    }

    /* 等待转换完成 */
    status = HAL_ADC_PollForConversion(&hadc, 1000000);
    if (status != HAL_OK) {
        /* 转换超时或错误 */
        return 0xFFFF;
    }

    /* 检查转换是否完成 */
    if (HAL_ADC_GetState(&hadc) & HAL_ADC_STATE_REG_EOC) {
        return HAL_ADC_GetValue(&hadc);
    }

    return 0xFFFF;
}

/**
 * @brief 在指定LED点亮下采样ADC值（多次采样取平均）
 * @param led 点亮的LED颜色
 * @return 平均ADC值
 */
static uint16_t sample_adc_with_led(LedColor led)
{
    uint32_t sum = 0;
    uint16_t samples[SAMPLE_COUNT];
    uint16_t min_val = 0xFFFF;
    uint16_t max_val = 0;

    /* 设置LED状态 */
    set_led(led);

    /* 等待LED稳定 */
    if (led != LED_NONE) {
        HAL_Delay(LED_STABLE_DELAY_MS);
    }

    /* 多次采样 */
    for (int i = 0; i < SAMPLE_COUNT; i++) {
        samples[i] = read_adc_value();
        /* 短暂延时，避免采样过快 */
        HAL_Delay(1);
    }

    /* 去极值平均滤波：去掉一个最大值和一个最小值，剩下的求平均 */
    /* 找出最大值和最小值并计算总和 */
    min_val = max_val = samples[0];
    sum = samples[0];
    for (int i = 1; i < SAMPLE_COUNT; i++) {
        uint16_t val = samples[i];
        sum += val;
        if (val < min_val) min_val = val;
        if (val > max_val) max_val = val;
    }
    /* 减去最大值和最小值 */
    sum = sum - min_val - max_val;
    /* 除以 (SAMPLE_COUNT - 2) */
    return (uint16_t)(sum / (SAMPLE_COUNT - 2));
}

/**
 * @brief 采样灰度传感器数据（白光LED版本）
 * @param data 存储采样数据的结构体指针
 */
static void sample_gray_sensor(GraySensorData *data)
{
#if SIMPLE_GRAY
    /* 简单单通道灰度采集算法 */
    uint32_t sum = 0;
    uint16_t samples[GRAY_SAMPLE_NUM];
    uint16_t min_val = 0xFFFF;
    uint16_t max_val = 0;

    /* 1. 采样环境光值（无LED点亮） */
#if USE_AMBIENT_COMP
    set_led(LED_NONE);
    HAL_Delay(LED_STABLE_DELAY_MS);
    for (int i = 0; i < GRAY_SAMPLE_NUM; i++) {
        samples[i] = read_adc_value();
        HAL_Delay(1);
    }
    /* 去极值平均滤波 */
    min_val = max_val = samples[0];
    sum = samples[0];
    for (int i = 1; i < GRAY_SAMPLE_NUM; i++) {
        uint16_t val = samples[i];
        sum += val;
        if (val < min_val) min_val = val;
        if (val > max_val) max_val = val;
    }
    sum = sum - min_val - max_val;
    data->ambient = (uint16_t)(sum / (GRAY_SAMPLE_NUM - 2));
#else
    data->ambient = 0;  /* 不使用环境光补偿 */
#endif

    /* 2. 采样反射光值（所有LED点亮） */
    set_led(LED_ALL);
    HAL_Delay(LED_STABLE_DELAY_MS);
    for (int i = 0; i < GRAY_SAMPLE_NUM; i++) {
        samples[i] = read_adc_value();
        HAL_Delay(1);
    }
    /* 去极值平均滤波 */
    min_val = max_val = samples[0];
    sum = samples[0];
    for (int i = 1; i < GRAY_SAMPLE_NUM; i++) {
        uint16_t val = samples[i];
        sum += val;
        if (val < min_val) min_val = val;
        if (val > max_val) max_val = val;
    }
    sum = sum - min_val - max_val;
    data->white_all = (uint16_t)(sum / (GRAY_SAMPLE_NUM - 2));

    /* 3. 计算灰度值（反射光 - 环境光） */
    int32_t gray = (int32_t)data->white_all - (int32_t)data->ambient;
    if (gray < 0) gray = 0;
    if (gray > 65535) gray = 65535;
    data->gray = (uint16_t)gray;

    /* 4. 二值化判断（可选） */
    // if (data->gray > GRAY_THRESHOLD) { /* 白色 */ } else { /* 黑色 */ }

    /* 5. 为了兼容旧数据结构，填充其他字段 */
    data->white1 = data->white_all;
    data->white2 = data->white_all;
    data->white3 = data->white_all;
#else
    /* 原始多LED采样算法 */
    /* 采样环境光值（无LED点亮） */
    data->ambient = sample_adc_with_led(LED_NONE);

    /* 采样白光LED1反射值 */
    data->white1 = sample_adc_with_led(LED_WHITE1);

    /* 采样白光LED2反射值 */
    data->white2 = sample_adc_with_led(LED_WHITE2);

    /* 采样白光LED3反射值 */
    data->white3 = sample_adc_with_led(LED_WHITE3);

    /* 采样所有LED同时点亮的反射值 */
    data->white_all = sample_adc_with_led(LED_ALL);

    /* 计算灰度值 */
    calculate_gray_value(data);
#endif
}

/**
 * @brief 计算灰度值（白光LED版本）
 * @param data 灰度传感器数据结构体指针
 *
 * 使用所有LED点亮时的反射值减去环境光值作为灰度值
 * Gray = white_all - ambient
 */
static void calculate_gray_value(GraySensorData *data)
{
    int32_t gray_value = 0;

#if GRAY_CALC_METHOD == GRAY_CALC_ALL_LED
    /* 方法1：使用所有LED同时点亮的值减去环境光值 */
    gray_value = (int32_t)data->white_all - (int32_t)data->ambient;

#elif GRAY_CALC_METHOD == GRAY_CALC_AVG
    /* 方法2：使用三个LED的平均值减去环境光值 */
    gray_value = ((int32_t)data->white1 + (int32_t)data->white2 + (int32_t)data->white3) / 3 - (int32_t)data->ambient;

#elif GRAY_CALC_METHOD == GRAY_CALC_MAX
    /* 方法3：使用三个LED的最大值减去环境光值 */
    int32_t max_led = data->white1;
    if (data->white2 > max_led) max_led = data->white2;
    if (data->white3 > max_led) max_led = data->white3;
    gray_value = max_led - (int32_t)data->ambient;

#else
    /* 默认方法：同ALL_LED */
    gray_value = (int32_t)data->white_all - (int32_t)data->ambient;
#endif

    /* 确保值不为负（环境光可能比反射光强） */
    if (gray_value < 0) gray_value = 0;

    /* 限制在16位范围内 */
    if (gray_value > 65535) gray_value = 65535;

    data->gray = (uint16_t)gray_value;
}

/**
 * @brief 发送灰度传感器数据（白光LED版本）
 * @param data 灰度传感器数据结构体指针
 */
static void send_gray_data(GraySensorData *data)
{
    /* 创建数据缓冲区 */
    uint8_t buffer[128];
    uint16_t len;

    /* 格式化数据：环境光,三个LED值,所有LED值,灰度值 */
    len = sprintf((char*)buffer, "%d",data->gray);

    /* 通过串口发送数据帧 */
    MultiUart_SendFrame(uart_send_more, buffer, len, 0xED);
}

/*********************************************END OF FILE**********************/

