#ifndef __PWM_H
#define __PWM_H

#include "stm32f10x.h"

/**
  * @brief  初始化 TIM2 的 PWM 信号，用于舵机控制。
  * 通道1 (PA0) 和 通道2 (PA1)
  * @param  无
  * @retval 无
  */
void PWM_Init(void);

/**
  * @brief  设置 TIM2_CH1 (PA0) 的脉冲值，控制舵机角度。
  * @param  Compare 脉冲值，范围通常为 50-250。
  * @retval 无
  */
void PWM_SetCompareA(uint16_t Compare);

/**
  * @brief  设置 TIM2_CH2 (PA1) 的脉冲值，控制舵机角度。
  * @param  Compare 脉冲值，范围通常为 50-250。
  * @retval 无
  */
void PWM_SetCompareB(uint16_t Compare);


#endif
