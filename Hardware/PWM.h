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


#endif
