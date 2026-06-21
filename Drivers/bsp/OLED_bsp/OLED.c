#include "OLED.h"
#include <string.h>
#include <math.h>

extern I2C_HandleTypeDef hi2c1;

#define OLED_ADDRESS 0x78

/* 软件I2C2引脚定义 (OLED2使用) - 使用CN9排针上的空闲引脚 */
#define SOFT_I2C2_SCL_PIN    GPIO_PIN_9
#define SOFT_I2C2_SDA_PIN    GPIO_PIN_10
#define SOFT_I2C2_GPIO_PORT  GPIOA

/* 软件I2C2延时控制 */
#define SOFT_I2C2_DELAY()    HAL_Delay_us(2)

/* 简单的微秒延时函数 */
static void HAL_Delay_us(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t cycles = us * (SystemCoreClock / 1000000);
    while ((DWT->CYCCNT - start) < cycles);
}

/* 软件I2C2 SCL置高 */
static void SOFT_I2C2_SCL_SET(void)
{
    HAL_GPIO_WritePin(SOFT_I2C2_GPIO_PORT, SOFT_I2C2_SCL_PIN, GPIO_PIN_SET);
}

/* 软件I2C2 SCL置低 */
static void SOFT_I2C2_SCL_CLR(void)
{
    HAL_GPIO_WritePin(SOFT_I2C2_GPIO_PORT, SOFT_I2C2_SCL_PIN, GPIO_PIN_RESET);
}

/* 软件I2C2 SDA置高 */
static void SOFT_I2C2_SDA_SET(void)
{
    HAL_GPIO_WritePin(SOFT_I2C2_GPIO_PORT, SOFT_I2C2_SDA_PIN, GPIO_PIN_SET);
}

/* 软件I2C2 SDA置低 */
static void SOFT_I2C2_SDA_CLR(void)
{
    HAL_GPIO_WritePin(SOFT_I2C2_GPIO_PORT, SOFT_I2C2_SDA_PIN, GPIO_PIN_RESET);
}

/* 软件I2C2 读取SDA状态 */
static uint8_t SOFT_I2C2_SDA_READ(void)
{
    return HAL_GPIO_ReadPin(SOFT_I2C2_GPIO_PORT, SOFT_I2C2_SDA_PIN);
}

/* 软件I2C2 起始信号 */
static void SOFT_I2C2_Start(void)
{
    SOFT_I2C2_SDA_SET();
    SOFT_I2C2_SCL_SET();
    SOFT_I2C2_DELAY();
    SOFT_I2C2_SDA_CLR();
    SOFT_I2C2_DELAY();
    SOFT_I2C2_SCL_CLR();
}

/* 软件I2C2 停止信号 */
static void SOFT_I2C2_Stop(void)
{
    SOFT_I2C2_SDA_CLR();
    SOFT_I2C2_SCL_SET();
    SOFT_I2C2_DELAY();
    SOFT_I2C2_SDA_SET();
    SOFT_I2C2_DELAY();
}

/* 软件I2C2 发送一个字节 */
static void SOFT_I2C2_SendByte(uint8_t dat)
{
    uint8_t i;
    for (i = 0; i < 8; i++)
    {
        if (dat & 0x80)
            SOFT_I2C2_SDA_SET();
        else
            SOFT_I2C2_SDA_CLR();
        dat <<= 1;
        SOFT_I2C2_DELAY();
        SOFT_I2C2_SCL_SET();
        SOFT_I2C2_DELAY();
        SOFT_I2C2_SCL_CLR();
        SOFT_I2C2_DELAY();
    }
    SOFT_I2C2_SDA_SET();  // 释放SDA，准备接收ACK
    SOFT_I2C2_DELAY();
    SOFT_I2C2_SCL_SET();
    SOFT_I2C2_DELAY();
    SOFT_I2C2_SCL_CLR();
    SOFT_I2C2_DELAY();
}

/* 软件I2C2 写入数据 */
static void SOFT_I2C2_Write(uint8_t addr, uint8_t reg, uint8_t data)
{
    SOFT_I2C2_Start();
    SOFT_I2C2_SendByte(addr);
    SOFT_I2C2_SendByte(reg);
    SOFT_I2C2_SendByte(data);
    SOFT_I2C2_Stop();
}


void OLED_WriteCommand(uint8_t Command)
{
	HAL_I2C_Mem_Write(&hi2c1, OLED_ADDRESS, 0x00, I2C_MEMADD_SIZE_8BIT, &Command, 1, 0xff);
}

void OLED_WriteData(uint8_t Data)
{
	HAL_I2C_Mem_Write(&hi2c1, OLED_ADDRESS, 0x40, I2C_MEMADD_SIZE_8BIT, &Data, 1, 0xff);
}

void OLED_SetCursor(uint8_t Y, uint8_t X)
{
	OLED_WriteCommand(0xB0 | Y);
	OLED_WriteCommand(0x10 | ((X & 0xF0) >> 4));
	OLED_WriteCommand(0x00 | (X & 0x0F));
}

void OLED_Clear(void)
{
	uint8_t i, j;
	for (j = 0; j < 8; j++)
	{
		OLED_SetCursor(j, 0);
		for (i = 0; i < 128; i++)
		{
			OLED_WriteData(0x00);
		}
	}
}

void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char)
{
	uint8_t i;
	OLED_SetCursor((Line - 1) * 2, (Column - 1) * 8);
	for (i = 0; i < 8; i++)
	{
		OLED_WriteData(OLED_F8x16[Char - ' '][i]);
	}
	OLED_SetCursor((Line - 1) * 2 + 1, (Column - 1) * 8);
	for (i = 0; i < 8; i++)
	{
		OLED_WriteData(OLED_F8x16[Char - ' '][i + 8]);
	}
}

void OLED_ShowString(uint8_t Line, uint8_t Column, char *String)
{
	uint8_t i;
	for (i = 0; String[i] != '\0'; i++)
	{
		OLED_ShowChar(Line, Column + i, String[i]);
	}
}

uint32_t OLED_Pow(uint32_t X, uint32_t Y)
{
	uint32_t Result = 1;
	while (Y--)
	{
		Result *= X;
	}
	return Result;
}

void OLED_ShowNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i;
	for (i = 0; i < Length; i++)
	{
		OLED_ShowChar(Line, Column + i, Number / OLED_Pow(10, Length - i - 1) % 10 + '0');
	}
}

void OLED_ShowSignedNum(uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length)
{
	uint8_t i;
	uint32_t Number1;
	if (Number >= 0)
	{
		OLED_ShowChar(Line, Column, '+');
		Number1 = Number;
	}
	else
	{
		OLED_ShowChar(Line, Column, '-');
		Number1 = -Number;
	}
	for (i = 0; i < Length; i++)
	{
		OLED_ShowChar(Line, Column + i + 1, Number1 / OLED_Pow(10, Length - i - 1) % 10 + '0');
	}
}

void OLED_ShowHexNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i, SingleNumber;
	for (i = 0; i < Length; i++)
	{
		SingleNumber = Number / OLED_Pow(16, Length - i - 1) % 16;
		if (SingleNumber < 10)
		{
			OLED_ShowChar(Line, Column + i, SingleNumber + '0');
		}
		else
		{
			OLED_ShowChar(Line, Column + i, SingleNumber - 10 + 'A');
		}
	}
}

void OLED_ShowBinNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i;
	for (i = 0; i < Length; i++)
	{
		OLED_ShowChar(Line, Column + i, Number / OLED_Pow(2, Length - i - 1) % 2 + '0');
	}
}

void OLED_Init(void)
{
	HAL_Delay(100);

	OLED_WriteCommand(0xAE); // 关闭显示

	OLED_WriteCommand(0xD5); // 设置显示时钟分频比/振荡器频率
	OLED_WriteCommand(0x80);

	OLED_WriteCommand(0xA8); // 设置多路复用率
	OLED_WriteCommand(0x3F);

	OLED_WriteCommand(0xD3); // 设置显示偏移
	OLED_WriteCommand(0x00);

	OLED_WriteCommand(0x40); // 设置显示开始行

	OLED_WriteCommand(0xA1); // 设置左右方向，0xA1正常 0xA0左右反置

	OLED_WriteCommand(0xC8); // 设置上下方向，0xC8正常 0xC0上下反置

	OLED_WriteCommand(0xDA); // 设置COM引脚硬件配置
	OLED_WriteCommand(0x12);

	OLED_WriteCommand(0x81); // 设置对比度控制
	OLED_WriteCommand(0xCF);

	OLED_WriteCommand(0xD9); // 设置预充电周期
	OLED_WriteCommand(0xF1);

	OLED_WriteCommand(0xDB); // 设置VCOMH取消选择级别
	OLED_WriteCommand(0x30);

	OLED_WriteCommand(0xA4); // 设置整个显示打开/关闭

	OLED_WriteCommand(0xA6); // 设置正常/倒转显示

	OLED_WriteCommand(0x8D); // 设置充电泵
	OLED_WriteCommand(0x14);

	OLED_WriteCommand(0xAF); // 开启显示

	OLED_Clear(); // OLED清屏
}

/* ========== OLED2函数 (使用软件I2C2: PB10-SCL, PB12-SDA) ========== */

void OLED2_WriteCommand(uint8_t Command)
{
	SOFT_I2C2_Write(OLED_ADDRESS, 0x00, Command);
}

void OLED2_WriteData(uint8_t Data)
{
	SOFT_I2C2_Write(OLED_ADDRESS, 0x40, Data);
}

void OLED2_SetCursor(uint8_t Y, uint8_t X)
{
	OLED2_WriteCommand(0xB0 | Y);
	OLED2_WriteCommand(0x10 | ((X & 0xF0) >> 4));
	OLED2_WriteCommand(0x00 | (X & 0x0F));
}

void OLED2_Clear(void)
{
	uint8_t i, j;
	for (j = 0; j < 8; j++)
	{
		OLED2_SetCursor(j, 0);
		for (i = 0; i < 128; i++)
		{
			OLED2_WriteData(0x00);
		}
	}
}

void OLED2_ShowChar(uint8_t Line, uint8_t Column, char Char)
{
	uint8_t i;
	OLED2_SetCursor((Line - 1) * 2, (Column - 1) * 8);
	for (i = 0; i < 8; i++)
	{
		OLED2_WriteData(OLED_F8x16[Char - ' '][i]);
	}
	OLED2_SetCursor((Line - 1) * 2 + 1, (Column - 1) * 8);
	for (i = 0; i < 8; i++)
	{
		OLED2_WriteData(OLED_F8x16[Char - ' '][i + 8]);
	}
}

void OLED2_ShowString(uint8_t Line, uint8_t Column, char *String)
{
	uint8_t i;
	for (i = 0; String[i] != '\0'; i++)
	{
		OLED2_ShowChar(Line, Column + i, String[i]);
	}
}

void OLED2_ShowNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i;
	for (i = 0; i < Length; i++)
	{
		OLED2_ShowChar(Line, Column + i, Number / OLED_Pow(10, Length - i - 1) % 10 + '0');
	}
}

void OLED2_ShowSignedNum(uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length)
{
	uint8_t i;
	uint32_t Number1;
	if (Number >= 0)
	{
		OLED2_ShowChar(Line, Column, '+');
		Number1 = Number;
	}
	else
	{
		OLED2_ShowChar(Line, Column, '-');
		Number1 = -Number;
	}
	for (i = 0; i < Length; i++)
	{
		OLED2_ShowChar(Line, Column + i + 1, Number1 / OLED_Pow(10, Length - i - 1) % 10 + '0');
	}
}

void OLED2_ShowHexNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i, SingleNumber;
	for (i = 0; i < Length; i++)
	{
		SingleNumber = Number / OLED_Pow(16, Length - i - 1) % 16;
		if (SingleNumber < 10)
		{
			OLED2_ShowChar(Line, Column + i, SingleNumber + '0');
		}
		else
		{
			OLED2_ShowChar(Line, Column + i, SingleNumber - 10 + 'A');
		}
	}
}

void OLED2_ShowBinNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i;
	for (i = 0; i < Length; i++)
	{
		OLED2_ShowChar(Line, Column + i, Number / OLED_Pow(2, Length - i - 1) % 2 + '0');
	}
}

void OLED2_Init(void)
{
	/* 初始化软件I2C引脚为高电平 */
	SOFT_I2C2_SCL_SET();
	SOFT_I2C2_SDA_SET();

	HAL_Delay(100);

	OLED2_WriteCommand(0xAE); // 关闭显示

	OLED2_WriteCommand(0xD5); // 设置显示时钟分频比/振荡器频率
	OLED2_WriteCommand(0x80);

	OLED2_WriteCommand(0xA8); // 设置多路复用率
	OLED2_WriteCommand(0x3F);

	OLED2_WriteCommand(0xD3); // 设置显示偏移
	OLED2_WriteCommand(0x00);

	OLED2_WriteCommand(0x40); // 设置显示开始行

	OLED2_WriteCommand(0xA1); // 设置左右方向，0xA1正常 0xA0左右反置

	OLED2_WriteCommand(0xC8); // 设置上下方向，0xC8正常 0xC0上下反置

	OLED2_WriteCommand(0xDA); // 设置COM引脚硬件配置
	OLED2_WriteCommand(0x12);

	OLED2_WriteCommand(0x81); // 设置对比度控制
	OLED2_WriteCommand(0xCF);

	OLED2_WriteCommand(0xD9); // 设置预充电周期
	OLED2_WriteCommand(0xF1);

	OLED2_WriteCommand(0xDB); // 设置VCOMH取消选择级别
	OLED2_WriteCommand(0x30);

	OLED2_WriteCommand(0xA4); // 设置整个显示打开/关闭

	OLED2_WriteCommand(0xA6); // 设置正常/倒转显示

	OLED2_WriteCommand(0x8D); // 设置充电泵
	OLED2_WriteCommand(0x14);

	OLED2_WriteCommand(0xAF); // 开启显示

	OLED2_Clear(); // OLED清屏
}
