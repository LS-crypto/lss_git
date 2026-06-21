/***********************************************************
* 模块名称：蜂鸣器驱动模块
* 文件名  ：BSP_BEEP.c
* 说明    ：驱动蜂鸣器（包括有源蜂鸣器和无源蜂鸣器）
* 版 本 号：V1.0
* 修改记录：
*           版本号       日期         作者        
*	          V1.0      2021-02-08    qiqiang        
*************************************************************/


/***************************************************************
                     本模块包含的头文件
***************************************************************/

#include "stm32f4xx_hal.h"
#include "bsp_beep.h"

/**************************************************************
                     本模块的数据类型、宏以及变量定义
**************************************************************/
// 定义蜂鸣器对象数据类型，采用结构体类型实现 
typedef struct   
{  
  GPIO_TypeDef  *Port;    // 端口号  
  uint16_t       Pin;     // 引脚号  
  BEEP_DRIVE     Level;   // 驱动方式  
} BEEP_TypeDef; 

// 对象实例化
BEEP_TypeDef  Beep = {0};   

/**************************************************
                       接口函数
**************************************************/
											
												 
/**********************************************************************
 * @name 	     BSP_BEEP_Config
 * @brief 	   Assign driver pin for BEEP.
 * @param[in]  port: Select the GPIO peripheral.
  *            This parameter can be one of following parameters:
 * @arg        GPIOA ~ GPIOI
 * @param[in]  pin : Specifies the port bit to be written.
 *             This parameter can be one of following parameters:
 * @arg        GPIO_PIN_0 ~ GPIO_PIN_15.
 * @param[in]  level: Driving mode of LED
 *             This parameter can be one of the LED_DRIVE enum values:
 * @arg        LOW_LEVEL : Low level drive
 * @arg        HIGH_LEVEL: High level drive
 * @return 	   None
 * @note       None
**********************************************************************/

void BSP_BEEP_Config(GPIO_TypeDef* port, uint16_t pin,BEEP_DRIVE level)
{
	// 配置蜂鸣器的属性：端口号、引脚号以及驱动方式
  Beep.Port   = port;
	Beep.Pin    = pin;
	Beep.Level  = level;
}

/**********************************************************************
 * @name 	     BSP_BEEP_On
 * @brief 	   Turns BEEP On
 * @param[in]  None
 * @return 	   None
 * @note
**********************************************************************/

void BSP_BEEP_On(void)
{
	if(Beep.Level)   // 高电平驱动
	{
		HAL_GPIO_WritePin(Beep.Port, Beep.Pin, GPIO_PIN_SET);
	}
	else             // 低电平驱动
	{
		HAL_GPIO_WritePin(Beep.Port, Beep.Pin, GPIO_PIN_RESET);
	}
}

/**********************************************************************
 * @name 	     BSP_BEEP_Off
 * @brief 	   Turns BEEP Off
 * @param[in]  None
 * @return 	   None
 * @note
**********************************************************************/

void BSP_BEEP_Off(void)
{
    if(Beep.Level)
	{
		HAL_GPIO_WritePin(Beep.Port, Beep.Pin, GPIO_PIN_RESET);
	}
	else
	{
		HAL_GPIO_WritePin(Beep.Port, Beep.Pin, GPIO_PIN_SET);
	}
}

							 
/***************************** (END OF FILE) *********************************/

