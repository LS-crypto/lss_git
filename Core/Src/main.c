/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : 基于STM32F411的篮球计分器主程序（最终LED逻辑适配）
  ******************************************************************************
  * @attention
  * 硬件平台:STM32F411RET6 + 2个0.96寸I2C OLED(128×64) + 蜂鸣器(TIM10_CH1) + 6个按键 + 4LED
  * OLED1: I2C1 (PB6/PB7)  OLED2: 软件I2C (PA9-SCL/PA10-SDA)
  * 功能说明:计分/犯规统计 + 10分钟倒计时 + OLED显示 + 蜂鸣器提示 + LED/串口状态输出
  * 核心逻辑:
  *  1. A队加分→LED1闪烁(灭→亮→灭)  2. B队加分→LED2闪烁(灭→亮→灭)
  *  3. 开始/继续倒计时→LED4常亮(灭→亮)  4. 暂停倒计时→LED4熄灭(亮→灭)
  *  5. A/B队犯规→LED3闪烁(灭→亮→灭)
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"    
#include "i2c.h"       
#include "tim.h"      
#include "usart.h"     
#include "gpio.h"    

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h> 
#include <string.h>   
#include "OLED.h"      
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/**
  * @brief  
  * @note   
  */
typedef enum {
    GAME_STOP = 0,     // 游戏停止（初始状态）
    GAME_RUNNING = 1,  // 游戏运行中（倒计时进行）
    GAME_PAUSE = 2     // 游戏暂停（倒计时暂停）
} Game_State;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define LED1_PIN      GPIO_PIN_0  // LED1引脚 - PC0
#define LED1_PORT     GPIOC       // LED1端口 - GPIOC
#define LED2_PIN      GPIO_PIN_1  // LED2引脚 - PC1
#define LED2_PORT     GPIOC       // LED2端口 - GPIOC
#define LED3_PIN      GPIO_PIN_2  // LED3引脚 - PC2
#define LED3_PORT     GPIOC       // LED3端口 - GPIOC
#define LED4_PIN      GPIO_PIN_3  // LED4引脚 - PC3
#define LED4_PORT     GPIOC       // LED4端口 - GPIOC

// 按键硬件引脚定义（IO口映射）
#define BTN1_PIN      GPIO_PIN_0  // 按键1（A队加分）- PA0
#define BTN1_PORT     GPIOA       // 按键1端口 - GPIOA
#define BTN2_PIN      GPIO_PIN_1  // 按键2（B队加分）- PA1
#define BTN2_PORT     GPIOA       // 按键2端口 - GPIOA
#define BTN3_PIN      GPIO_PIN_0  // 按键3（开始游戏）- PB0
#define BTN3_PORT     GPIOB       // 按键3端口 - GPIOB
#define BTN4_PIN      GPIO_PIN_1  // 按键4（暂停/继续）- PB1
#define BTN4_PORT     GPIOB       // 按键4端口 - GPIOB
#define BTN5_PIN      GPIO_PIN_4  // 按键5（A队犯规）- PA4
#define BTN5_PORT     GPIOA       // 按键5端口 - GPIOA
#define BTN6_PIN      GPIO_PIN_5  // 按键6（B队犯规）- PA5
#define BTN6_PORT     GPIOA       // 按键6端口 - GPIOA

// 蜂鸣器定时器通道定义
#define BUZZER_CHANNEL TIM_CHANNEL_1  // 蜂鸣器PWM输出通道 - TIM10_CH1

// 游戏参数配置
#define GAME_TIME     2400           // 游戏总时长（秒）- 40分钟=2400秒
#define LED_BLINK_MS  200            // LED闪烁时长（毫秒）
#define BUZZER_MS     200            // 蜂鸣器鸣叫时长（毫秒）
#define UART_BUFF_LEN 128            // 串口发送缓冲区长度
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
// LED电平定义（高电平点亮，低电平熄灭，适配硬件接线）
#define LED_ON(LEDx)   HAL_GPIO_WritePin(LEDx##_PORT, LEDx##_PIN, GPIO_PIN_SET)    // 点亮LED（高电平有效）
#define LED_OFF(LEDx)  HAL_GPIO_WritePin(LEDx##_PORT, LEDx##_PIN, GPIO_PIN_RESET)  // 熄灭LED（低电平有效）
#define BTN_PRESSED(BTNx) (HAL_GPIO_ReadPin(BTNx##_PORT, BTNx##_PIN) == GPIO_PIN_RESET)  // 判断按键是否按下（低电平有效）
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
// 游戏数据存储变量
uint16_t teamA_score = 0;    // A队得分
uint16_t teamB_score = 0;    // B队得分
uint8_t  teamA_foul = 0;     // A队犯规次数
uint8_t  teamB_foul = 0;     // B队犯规次数
uint32_t game_seconds = GAME_TIME;  // 剩余游戏时间（秒）
Game_State game_state = GAME_STOP;  // 游戏当前状态（初始为停止）

// 24秒进攻计时器
uint8_t attack_seconds = 24;  // 24秒进攻倒计时
uint32_t attack_tick = 0;     // 24秒倒计时基准

// 功能辅助变量
uint8_t uart_buff[UART_BUFF_LEN];   // 串口发送缓冲区
uint32_t tick_count = 0;            // 时间基准计数器（用于秒级计时）
/* USER CODE END PV */

/* Function prototypes -------------------------------------------------------*/
void SystemClock_Config(void);      // 系统时钟配置函数声明
/* USER CODE BEGIN PFP */
void Button_Process(void);          // 按键处理函数声明
void Game_Time_Process(void);       // 游戏时间处理函数声明
void Attack_Time_Process(void);     // 24秒进攻计时处理函数声明
void OLED_Update_Display(void);     // OLED显示更新函数声明
void UART_Send_Status(void);        // 串口状态发送函数声明
void Buzzer_Beep(uint32_t ms);      // 蜂鸣器控制函数声明
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/************************* 功能函数实现 *************************/
/**
  * @brief  蜂鸣器控制函数
  * @param  ms: 蜂鸣器鸣叫时长（毫秒）
  * @retval 无
  * @note   通过TIM10的PWM输出控制蜂鸣器，占空比固定为500（需根据硬件调整）
  */
void Buzzer_Beep(uint32_t ms) {
    __HAL_TIM_SET_COMPARE(&htim10, BUZZER_CHANNEL, 500);  // 设置PWM占空比（500为中间值）
    HAL_TIM_PWM_Start(&htim10, BUZZER_CHANNEL);           // 启动TIM10的PWM输出
    HAL_Delay(ms);                                        // 保持鸣叫指定时长
    __HAL_TIM_SET_COMPARE(&htim10, BUZZER_CHANNEL, 0);    // 关闭PWM输出（占空比设为0）
    HAL_TIM_PWM_Stop(&htim10, BUZZER_CHANNEL);            // 停止TIM10的PWM输出
}

/**
  * @brief  串口状态发送函数
  * @param  无
  * @retval 无
  * @note   将当前游戏状态（得分/犯规/时间/状态）通过串口2发送
  */
void UART_Send_Status(void) {
    memset(uart_buff, 0, UART_BUFF_LEN);                 // 清空串口缓冲区
    // 格式化游戏状态字符串（犯规次数最大显示5）
    uint8_t foul_a = (teamA_foul > 5) ? 5 : teamA_foul;
    uint8_t foul_b = (teamB_foul > 5) ? 5 : teamB_foul;
    sprintf((char*)uart_buff,                  
            "A_SCORE:%d,B_SCORE:%d,A_FOUL:%d,B_FOUL:%d,TIME:%d,ATTACK:%d,STATE:%d\r\n",
            teamA_score, teamB_score, foul_a, foul_b, game_seconds, attack_seconds, game_state);
    // 通过串口2发送状态字符串，超时时间100ms
    HAL_UART_Transmit(&huart2, uart_buff, strlen((char*)uart_buff), 100); 
}

/**
  * @brief  OLED显示更新函数（OLED1显示得分犯规，OLED2显示倒计时状态）
  * @param  无
  * @retval 无
  * @note   OLED1:得分犯规  OLED2:40分钟倒计时+24秒进攻计时+游戏状态
  */
void OLED_Update_Display(void) {
    // ========== OLED1显示：HOME vs AWAY 比分 犯规 ==========
    
    // 第1行：队伍名称 HOME vs AWAY
    OLED_ShowString(1, 2, "HOME  :  AWAY");  // 第1行
    
    // 第2行：比分
    char score_str[20] = {" 00  -  00   "};  // 固定长度模板
    sprintf(score_str, " %02d  -  %02d   ", teamA_score, teamB_score);
    OLED_ShowString(2, 3, score_str);  // 第2行
    
    // 第3行：犯规次数
    char foul_str[20] = {"FOUL:  0    0"};  // 固定长度模板
    sprintf(foul_str, "FOUL:  %d  %d", teamA_foul, teamB_foul);
    OLED_ShowString(3, 2, foul_str);  // 第3行
    
    // ========== OLED2显示：40分钟倒计时+24秒进攻计时+游戏状态 ==========
    
    // 第1行：40分钟倒计时
    char time_str[20] = {"TIME:  00:00"};  // 固定长度模板
    uint8_t min = game_seconds / 60;
    uint8_t sec = game_seconds % 60;
    sprintf(time_str, "TIME:  %02d:%02d", min, sec);
    OLED2_ShowString(1, 3, time_str);  // 第1行
    
    // 第2行：24秒进攻计时
    char attack_str[10];
    sprintf(attack_str, "shot:  %02d", attack_seconds);
    OLED2_ShowString(2, 3, attack_str);  // 第2行
    
    // 第3行：游戏状态
    char state_str[20] = {"STATE: STOP"};  // 固定长度模板
    switch(game_state) {
        case GAME_STOP:
            sprintf(state_str, "STATE: STOP");
            break;
        case GAME_RUNNING:
            sprintf(state_str, "STATE: RUN ");  // 空格对齐，保持长度一致
            break;
        case GAME_PAUSE:
            sprintf(state_str, "STATE: PAUSE");
            break;
        default:
            sprintf(state_str, "STATE: ERR ");  // 空格对齐
    }
    OLED2_ShowString(3, 3, state_str);  // 第3行
}

/**
  * @brief  游戏时间处理函数
  * @param  无
  * @retval 无
  * @note   每秒更新一次剩余时间，仅在游戏运行状态且时间>0时生效
  */
void Game_Time_Process(void) {
    // 判断是否达到1秒计时周期（HAL_GetTick()返回系统启动后的毫秒数）
    if(HAL_GetTick() - tick_count >= 1000) {
        tick_count = HAL_GetTick();  // 更新时间基准
        
        // 游戏运行中且剩余时间>0时，倒计时减1
        if(game_state == GAME_RUNNING && game_seconds > 0) {
            game_seconds--;          // 剩余时间减1秒
            OLED_Update_Display();   // 更新OLED显示
            UART_Send_Status();      // 发送当前状态到串口
            
            // 关键时刻蜂鸣器提醒（40/30/20/10/0分钟）
            if(game_seconds == 2400 || game_seconds == 1800 || 
               game_seconds == 1200 || game_seconds == 600 || game_seconds == 0) {
                Buzzer_Beep(1000);  // 蜂鸣器长响1秒
            }
        }
        
        // 时间到0时，游戏停止
        if(game_seconds == 0 && game_state == GAME_RUNNING) {
            game_state = GAME_STOP; // 游戏停止
            LED_OFF(LED4);          // LED4熄灭
            Buzzer_Beep(2000);      // 游戏结束长响2秒
            OLED_Update_Display();  // 更新显示
            UART_Send_Status();     // 发送状态
        }
    }
}

/**
  * @brief  24秒进攻计时处理函数
  * @param  无
  * @retval 无
  * @note   仅在游戏运行状态时倒计时，暂停或停止时暂停倒计时
  */
void Attack_Time_Process(void) {
    // 判断是否达到1秒计时周期
    if(HAL_GetTick() - attack_tick >= 1000) {
        attack_tick = HAL_GetTick();  // 更新时间基准
        
        // 游戏运行中且24秒倒计时>0时，倒计时减1
        if(game_state == GAME_RUNNING && attack_seconds > 0) {
            attack_seconds--;          // 24秒倒计时减1
            OLED_Update_Display();    // 更新OLED2显示
            
            // 24秒倒计时到0时触发蜂鸣器警告
            if(attack_seconds == 0) {
                Buzzer_Beep(500);     // 蜂鸣器长响500ms警告
            }
        }
    }
}

/**
  * @brief  按键处理函数（最终LED逻辑适配）
  * @param  无
  * @retval 无
  * @note   1.A队加分→LED1闪烁 2.B队加分→LED2闪烁 
  *         3.开始/继续→LED4常亮 4.暂停→LED4熄灭 5.犯规→LED3闪烁
  */
void Button_Process(void) {
    // 按键1：A队加分 → LED1闪烁（灭→亮→灭）
    if(BTN_PRESSED(BTN1)) {
        HAL_Delay(10); // 10ms软件消抖
        if(BTN_PRESSED(BTN1)) { 
            teamA_score++;              // A队得分+1
            LED_ON(LED1);               // LED1灭→亮
            HAL_Delay(LED_BLINK_MS);    // 保持点亮200ms
            LED_OFF(LED1);              // LED1亮→灭
            OLED_Update_Display();      // 更新OLED显示
            UART_Send_Status();         // 发送状态到串口
            while(BTN_PRESSED(BTN1));   // 等待按键释放（防止长按重复触发）
        }
    }

    // 按键2：B队加分 → LED2闪烁（灭→亮→灭）
    if(BTN_PRESSED(BTN2)) {
        HAL_Delay(10); // 10ms软件消抖
        if(BTN_PRESSED(BTN2)) { 
            teamB_score++;              // B队得分+1
            LED_ON(LED2);               // LED2灭→亮
            HAL_Delay(LED_BLINK_MS);    // 保持点亮200ms
            LED_OFF(LED2);              // LED2亮→灭
            OLED_Update_Display();      // 更新OLED显示
            UART_Send_Status();         // 发送状态到串口
            while(BTN_PRESSED(BTN2));   // 等待按键释放
        }
    }

    // 按键3：开始游戏 → LED4常亮（灭→亮）+ 重置24秒进攻计时
    if(BTN_PRESSED(BTN3)) {
        HAL_Delay(10); // 10ms软件消抖
        if(BTN_PRESSED(BTN3)) { 
            game_state = GAME_RUNNING;  // 设置游戏状态为运行
            Buzzer_Beep(500);     // 蜂鸣器提示（与LED同步）
            game_seconds = GAME_TIME;   // 重置剩余时间为10分钟
            attack_seconds = 24;        // 重置24秒进攻计时
            attack_tick = HAL_GetTick(); // 重置24秒计时基准
            LED_ON(LED4);               // LED4灭→亮（常亮）
            OLED_Update_Display();      // 更新OLED显示
            UART_Send_Status();         // 发送状态到串口
            while(BTN_PRESSED(BTN3));   // 等待按键释放
        }
    }

    // 按键4：暂停/继续游戏 
    if(BTN_PRESSED(BTN4)) {
        HAL_Delay(10); // 10ms软件消抖
        if(BTN_PRESSED(BTN4)) { 
            if(game_state == GAME_RUNNING) {
                // 游戏运行中→暂停：LED4亮→灭
                Buzzer_Beep(500);     // 蜂鸣器提示（与LED同步）
                game_state = GAME_PAUSE;
                LED_OFF(LED4);          // LED4熄灭
            } else if(game_state == GAME_PAUSE) {
                // 游戏暂停中→继续：LED4灭→亮+重置24秒进攻计时
                Buzzer_Beep(500);     // 蜂鸣器提示（与LED同步）
                game_state = GAME_RUNNING;
                LED_ON(LED4);           // LED4常亮
                attack_seconds = 24;    // 重置24秒进攻计时
                attack_tick = HAL_GetTick(); // 重置24秒计时基准
            }
            OLED_Update_Display();      // 更新OLED显示
            UART_Send_Status();         // 发送状态到串口
            while(BTN_PRESSED(BTN4));   // 等待按键释放
        }
    }

    // 按键5：A队犯规 → LED3闪烁（灭→亮→灭）+ 蜂鸣器提示
    if(BTN_PRESSED(BTN5)) {
        HAL_Delay(10); // 10ms软件消抖
        if(BTN_PRESSED(BTN5)) { 
            LED_ON(LED3);               // LED3灭→亮
            Buzzer_Beep(BUZZER_MS);    // 蜂鸣器提示（与LED同步）
            LED_OFF(LED3);              // LED3亮→灭
            if(teamA_foul < 5) {         // 只有犯规次数<5时才增加
                teamA_foul++;           // A队犯规次数+1
            }
            OLED_Update_Display();      // 更新OLED显示（犯规次数已达5则不再增加）
            UART_Send_Status();         // 发送状态到串口
            while(BTN_PRESSED(BTN5));   // 等待按键释放
        }
    }

    // 按键6：B队犯规 → LED3闪烁（灭→亮→灭）+ 蜂鸣器提示
    if(BTN_PRESSED(BTN6)) {
        HAL_Delay(10); // 10ms软件消抖
        if(BTN_PRESSED(BTN6)) { 
            LED_ON(LED3);               // LED3灭→亮
            Buzzer_Beep(BUZZER_MS);     // 蜂鸣器提示（与LED同步）
            LED_OFF(LED3);               // LED3亮→灭
            if(teamB_foul < 5) {         // 只有犯规次数<5时才增加
                teamB_foul++;           // B队犯规次数+1
            }
            OLED_Update_Display();      // 更新OLED显示（犯规次数已达5则不再增加）
            UART_Send_Status();         // 发送状态到串口
            while(BTN_PRESSED(BTN6));   // 等待按键释放
        }
    }
}
/* USER CODE END 0 */

/**
  * @brief  应用程序入口函数
  * @retval int
  * @note   初始化硬件外设，进入主循环处理按键和时间逻辑
  */
int main(void)
{
  /* USER CODE BEGIN 1 */
  /* USER CODE END 1 */

  /* MCU初始化配置--------------------------------------------------------*/
  HAL_Init();             // 初始化HAL库
  SystemClock_Config();   // 配置系统时钟
  MX_GPIO_Init();         // 初始化GPIO（LED/按键/软件I2C2引脚）
  MX_I2C1_Init();         // 初始化I2C1（OLED1通信）
  MX_TIM10_Init();        // 初始化TIM10（蜂鸣器PWM）
  MX_USART2_UART_Init();  // 初始化USART2（串口通信）

  /* USER CODE BEGIN 2 */
  // 启用DWT用于微秒延时（软件I2C需要）
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CYCCNT = 0;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
  
  // 外设初始化后配置
  OLED_Init();            // 初始化OLED1显示屏
  OLED2_Init();           // 初始化OLED2显示屏（软件I2C）
  // 强制初始化所有LED为熄灭状态（初始状态）
  LED_OFF(LED1);          
  LED_OFF(LED2);
  LED_OFF(LED3);
  LED_OFF(LED4);
  tick_count = HAL_GetTick();     // 初始化游戏时间基准计数器
  attack_tick = HAL_GetTick();    // 初始化24秒进攻计时基准

  // 初始化显示和串口输出
  OLED_Update_Display();  // 初始显示游戏状态
  UART_Send_Status();     // 初始发送状态到串口
  /* USER CODE END 2 */

  /* 无限循环 */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    Button_Process();        // 按键扫描与处理
    Game_Time_Process();    // 游戏时间倒计时处理
    Attack_Time_Process();   // 24秒进攻计时处理
    HAL_Delay(10);          // 10ms延时，降低CPU占用率
  }
  /* USER CODE END 3 */
}

/**
  * @brief  系统时钟配置函数
  * @retval 无
  * @note   配置系统时钟为HSI（内部高速时钟），无PLL倍频
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** 配置主内部稳压器输出电压
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** 初始化RCC振荡器参数
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** 初始化CPU、AHB和APB总线时钟
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
/* USER CODE END 4 */

/**
  * @brief  错误处理函数
  * @retval 无
  * @note   发生硬件初始化错误时，LED3闪烁报警
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  __disable_irq();  // 关闭全局中断
  while (1)
  {
    // 错误提示：LED3间隔200ms闪烁
    LED_ON(LED3);
    HAL_Delay(200);
    LED_OFF(LED3);
    HAL_Delay(200);
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef USE_FULL_ASSERT
/**
  * @brief  断言失败处理函数
  * @param  file: 断言失败的文件名称
  * @param  line: 断言失败的行号
  * @retval 无
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* 用户可在此添加自定义断言失败处理逻辑 */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */