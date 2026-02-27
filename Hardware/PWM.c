#include "stm32f10x.h" // Device header

/**
  * @brief  PWM 信号初始化
  * @param  无
  * @retval 无
  */
void PWM_Init(void)
{
    /* 开启时钟 */
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    /* GPIO 初始化：PA0 (TIM2_CH1), PA1 (TIM2_CH2) */
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* 时基单元配置 */
    // 频率 = 72MHz / (720-1+1) / (2000-1+1) = 50Hz
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
    TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInitStructure.TIM_Period = 20000 - 1;       // 自动重装载值
    TIM_TimeBaseInitStructure.TIM_Prescaler = 72 - 1;      // 预分频值
    TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStructure);

    /* PWM 输出比较配置 */
    TIM_OCInitTypeDef TIM_OCInitStructure;
    TIM_OCStructInit(&TIM_OCInitStructure);
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    // 初始脉冲值，可以设置为中间值，例如 150，对应 1.5ms
    TIM_OCInitStructure.TIM_Pulse = 150; 

    // 通道 1 (PA0)
    TIM_OC1Init(TIM2, &TIM_OCInitStructure); 
    TIM_OC1PreloadConfig(TIM2, TIM_OCPreload_Enable);
    
    // 通道 2 (PA1)
    TIM_OC2Init(TIM2, &TIM_OCInitStructure);
    TIM_OC2PreloadConfig(TIM2, TIM_OCPreload_Enable);

    /* 启动定时器 */
    TIM_Cmd(TIM2, ENABLE);
}

/**
  * @brief  设置通道 A (PA0) 的脉冲值
  * @param  Compare 脉冲值，范围通常在 50 (0度) 到 250 (180度) 之间
  * @retval 无
  */
void PWM_SetCompareA(uint16_t Compare)
{
    TIM_SetCompare1(TIM2, Compare);
}

/**
  * @brief  设置通道 B (PA1) 的脉冲值
  * @param  Compare 脉冲值，范围通常在 50 (0度) 到 250 (180度) 之间
  * @retval 无
  */
void PWM_SetCompareB(uint16_t Compare)
{
    TIM_SetCompare2(TIM2, Compare);
}
