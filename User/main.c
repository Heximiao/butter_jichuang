#include "stm32f10x.h"
#include "Delay.h"
#include "OLED.h"
#include "Key.h"
#include "Motor.h"
#include "HCSR04.h"
#include "Buzzer.h"
#include "elrs.h"
#include <math.h>

#define M_PI 3.1415926535897932384

// 定义电机旋转参数
#define ROTATION_TIME_MS 100 // 电机旋转时间：0.5 秒 (对应大约 90 度)
#define MOTOR_SPEED_FWD 80    // 直流电机 80% 占空比
#define MOTOR_SPEED_STOP 0    // 停止

extern ELRS_Data elrs_data;

// 简单的 map 函数
long map(long x, long in_min, long in_max, long out_min, long out_max) {
    if (in_min == in_max) return out_min;
    return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

int main(void)
{
    OLED_Init();
    Key_Init();
    Servo_Init();
    HCSR04_Init();
    ELRS_Init();

    OLED_Clear();
    OLED_ShowString(1, 1, "Throttle:");
    OLED_ShowString(2, 1, "Roll:");
    OLED_ShowString(3, 1, "Pitch:");
    OLED_ShowString(4, 1, "D Button:"); 

    int32_t throttle_val;
    int32_t roll_val;
    int32_t pitch_val;
//    int32_t slider_val;

//    int32_t servo_angle_A;
//    int32_t servo_angle_B;

    // ============== 立翅状态变量 =============
    
    static int wing_current_state = 0; 
    // 记录上一次按钮D的状态，用于检测上升沿
    static int last_button_D_state = 0;
 
    // 上电安全：先给电调发送中立信号
    Delay_ms(2000);   // 给电调上电初始化时间

    while (1)
    {
        // 获取遥控器数据
        throttle_val = elrs_data.Left_Y;  // 油门
        roll_val     = elrs_data.Right_X;
        pitch_val    = elrs_data.Right_Y;
//        slider_val   = elrs_data.S1;      // 滑杆
        
        // 获取按钮D（通道12）的状态
        int current_button_D_state = elrs_data.D; 

        // OLED 显示遥控输入
        OLED_ShowSignedNum(1, 10, throttle_val, 4);
        OLED_ShowSignedNum(2, 7, roll_val, 4);
        OLED_ShowSignedNum(3, 8, pitch_val, 4);
        
        OLED_ShowSignedNum(4, 10, current_button_D_state, 1);

		if (throttle_val > 10) 
			{
				// 将遥控器信号直接映射到 0-100 的占空比
				int32_t dc_speed = map(throttle_val, 10, 100, 0, 100);
				Motor_SetSpeed(dc_speed);
			}
		else if (current_button_D_state == 1 && last_button_D_state == 0)
			{
				// 点击 D 键，电机全速转动一下
				Motor_SetSpeed(MOTOR_SPEED_FWD);
				Delay_ms(ROTATION_TIME_MS);
				Motor_SetSpeed(MOTOR_SPEED_STOP);
				wing_current_state = (wing_current_state + 1) % 4;
			}
		else
			{
				Motor_SetSpeed(MOTOR_SPEED_STOP);
			}

        // 循环结束前，更新按钮状态，为下一次上升沿检测做准备
        last_button_D_state = current_button_D_state;

        Delay_ms(20);  // 50Hz 刷新频率
		//接收机的黄色线接A2
    }
}
