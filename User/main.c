#include "stm32f10x.h"
#include "Delay.h"
#include "OLED.h"
#include "Motor.h"
#include "Key.h"
#include "Servo.h"
#include "HCSR04.h"
#include "Buzzer.h"
#include "elrs.h"
#include <math.h> 

// 手动定义 M_PI
#define M_PI 3.1415926535897932384

extern ELRS_Data elrs_data;

// 实现一个简单的 map 函数
long map(long x, long in_min, long in_max, long out_min, long out_max) {
  if (in_min == in_max) return out_min;
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

// 用来控制扑翼周期的计时器
int wing_timer = 0;

int main(void)
{
    OLED_Init();
    Motor_Init();
    Key_Init();
    Servo_Init();
    HCSR04_Init();
    ELRS_Init();

    OLED_Clear();
    OLED_ShowString(1, 1, "Throttle:");
    OLED_ShowString(2, 1, "Roll:");
    OLED_ShowString(3, 1, "Pitch:");
    OLED_ShowString(4, 1, "Slider:");
    //OLED_ShowString(5, 1, "ServoA:");
    //OLED_ShowString(6, 1, "ServoB:");

    int32_t throttle_val;
    int32_t roll_val;
    int32_t pitch_val;
    int32_t slider_val;
    
    int32_t servo_A_angle;
    int32_t servo_B_angle;

    int32_t sj_pitch; 
    int32_t cs_roll;  
    int32_t fd_amp;   
    int32_t ys_freq;  

    int32_t center_angle = 90; 
    float wing_pos;

    while (1)
    {
        // 获取遥控器通道数据
        throttle_val = elrs_data.Left_Y;
        roll_val = elrs_data.Right_X;
        pitch_val = elrs_data.Right_Y;
        slider_val = elrs_data.S1;

        // 映射遥控器值到控制参数
        sj_pitch = map(pitch_val, -100, 100, -20, 20); 
        cs_roll = map(roll_val, -100, 100, -10, 10);   
        ys_freq = map(throttle_val, 0, 100, 40, 1); // 调整延时范围，使频率变化明显
        fd_amp = map(slider_val, -100, 100, 20, 50);

        // 刷新 OLED
        OLED_ShowSignedNum(1, 10, throttle_val, 4);
        OLED_ShowSignedNum(2, 7, roll_val, 4);
        OLED_ShowSignedNum(3, 8, pitch_val, 4);
        OLED_ShowSignedNum(4, 9, slider_val, 4);
        
        // 扑翼控制逻辑
        if (throttle_val > 10) 
        {
            // 扑翼模式
            // 每循环一次，时间变量 wing_timer 增加一个步长
            wing_timer += 30;
            if(wing_timer > 360) {
                wing_timer = 0; // 超过一个周期后归零
            }

            // 直接计算当前周期的余弦值
            wing_pos = cos(wing_timer * M_PI / 180.0);
            
            // 计算舵机最终角度
            servo_A_angle = center_angle - (fd_amp + cs_roll) * wing_pos + sj_pitch;
            servo_B_angle = center_angle + (fd_amp - cs_roll) * wing_pos - sj_pitch;

            if (servo_A_angle > 180) servo_A_angle = 180;
            if (servo_A_angle < 0) servo_A_angle = 0;
            if (servo_B_angle > 180) servo_B_angle = 180;
            if (servo_B_angle < 0) servo_B_angle = 0;
            
            // 单次设置舵机角度
            Servo_SetAngleA(servo_A_angle);
            Servo_SetAngleB(servo_B_angle);
        }
        else
        {
            if (slider_val > 5)
				{
					int val = 90 - slider_val;
					int valA = slider_val + 80;
					if (val<0) val = 0;
					Servo_SetAngleA(valA);
					Servo_SetAngleB(val);
				}
			else
			{
				// 待机模式
				wing_timer = 0; // 停止计时
				Servo_SetAngleA(center_angle);
				Servo_SetAngleB(center_angle);
			}
        }

        //OLED_ShowSignedNum(5, 7, servo_A_angle, 4);
        //OLED_ShowSignedNum(6, 7, servo_B_angle, 4);
        
        // 使用油门控制整个循环的延时，从而控制扑翼频率
        Delay_ms(ys_freq); 
    }
}
