#include "stm32f10x.h" // Device header

/**
 * @brief  PWM 信号初始化 (四通道：PA0, PA1, PA6, PA7)
 * @param  无
 * @retval 无
 */
void PWM_Init(void)
{
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2 | RCC_APB1Periph_TIM3, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    
    // PA1 (TIM2_CH2) 和 PA6 (TIM3_CH1) 是你原理图上接 DRV8870 的引脚
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_6; 
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
    TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
    
    // 重新设定频率：目标 10kHz
    // 频率 = 72MHz / (PSC+1) / (ARR+1) = 72,000,000 / 72 / 100 = 10,000Hz
    TIM_TimeBaseInitStructure.TIM_Period = 100 - 1;       // ARR：现在占空比范围是 0-100
    TIM_TimeBaseInitStructure.TIM_Prescaler = 72 - 1;    // PSC
    TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;
    
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStructure);
    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseInitStructure);

    TIM_OCInitTypeDef TIM_OCInitStructure;
    TIM_OCStructInit(&TIM_OCInitStructure);
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_Pulse = 0; // 初始停止

    TIM_OC2Init(TIM2, &TIM_OCInitStructure); // PA1
    TIM_OC1Init(TIM3, &TIM_OCInitStructure); // PA6

    TIM_Cmd(TIM2, ENABLE);
    TIM_Cmd(TIM3, ENABLE);
}

