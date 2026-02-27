#include "stm32f10x.h"                  // Device header
#include "PWM.h"

/**
  * 函    数：舵机初始化
  * 参    数：无
  * 返 回 值：无
  */
void Servo_Init(void)
{
	PWM_Init();									//初始化舵机的底层PWM
}

/**
  * 函    数：舵机设置角度
  * 参    数：Angle 要设置的舵机角度，范围：0~180
  * 返 回 值：无
  */
// 速度范围建议：-100 到 100
void Motor_SetSpeed(int16_t speed)
{
    if (speed >= 0) // 正转
    {
        // IN1 (PA6) 给 PWM，IN2 (PA1) 给 0
        TIM_SetCompare1(TIM3, speed); 
        TIM_SetCompare2(TIM2, 0);
    }
    else // 反转
    {
        // IN1 (PA6) 给 0，IN2 (PA1) 给 PWM
        TIM_SetCompare1(TIM3, 0);
        TIM_SetCompare2(TIM2, -speed);
    }
}
