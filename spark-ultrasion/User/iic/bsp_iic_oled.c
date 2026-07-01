/**
  ******************************************************************************
  * @file     bsp_iic_oled.c
  * @author   embedfire
  * @version  V1.0
  * @date     2024
  * @brief    IIC OLED应用接口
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
#include "iic/bsp_iic_oled.h"


I2C_HandleTypeDef I2cHandle;


void Bsp_IIC_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_I2C_CLK_ENABLE();                                 /* I2C clock enable */
  __HAL_RCC_GPIOB_CLK_ENABLE();                               /* GPIOB clock enable */

  /**I2C pin configuration
  PB3     ------> I2C1_SCL
  PB4     ------> I2C1_SDA
  */
  GPIO_InitStruct.Pin = GPIO_PIN_3 | GPIO_PIN_4;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;                     /* open drain */
  GPIO_InitStruct.Pull = GPIO_PULLUP;                         /* pull up */
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;          
  GPIO_InitStruct.Alternate = GPIO_AF6_I2C1;                   /* Reuse as I2C */
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);                     /* GPIO initialization */
  
  /*Reset I2C*/
  __HAL_RCC_I2C_FORCE_RESET();
  __HAL_RCC_I2C_RELEASE_RESET();

}


void Bsp_IIC_Init(void)
{
    Bsp_IIC_GPIO_Init();
    
    I2cHandle.Instance             = I2C;  
    I2cHandle.Mode                 = HAL_I2C_MODE_MASTER;  
    I2cHandle.Init.ClockSpeed      = I2C_SPEEDCLOCK;            
    I2cHandle.Init.DutyCycle       = I2C_DUTYCYCLE;             
    I2cHandle.Init.OwnAddress1     = I2C_ADDRESS;               
    I2cHandle.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;   
    I2cHandle.Init.NoStretchMode   = I2C_NOSTRETCH_DISABLE;  
    
    HAL_I2C_Init(&I2cHandle);
}


 /**
  * @brief  I2C_WriteByte，向OLED寄存器地址写一个byte的数据
  * @param  addr：寄存器地址
	*					data：要写入的数据
  * @retval 无
  */
void I2C_WriteByte(uint8_t addr,uint8_t data)
{
    HAL_I2C_Mem_Write(&I2cHandle, I2C_ADDRESS, addr, 1, &data, 1, 1000);
}

 /**
  * @brief  WriteCmd，向OLED写入命令
  * @param  I2C_Command：命令代码
  * @retval 无
  */
void WriteCmd(unsigned char I2C_Command)//写命令
{
	I2C_WriteByte(0x00, I2C_Command);
}


 /**
  * @brief  WriteDat，向OLED写入数据
  * @param  I2C_Data：数据
  * @retval 无
  */
void WriteDat(unsigned char I2C_Data)//写数据
{
	I2C_WriteByte(0x40, I2C_Data);
}
















