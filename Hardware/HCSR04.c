#include "stm32f10x.h"
#include "HCSR04.h"
#include "Delay.h"

void HCSR04_Init(void)
{
	// 开启GPIO时钟
	RCC_APB2PeriphClockCmd(Trig_RCC | Echo_RCC, ENABLE);

	GPIO_InitTypeDef GPIO_InitStructure;

	// Trig - 输出推挽
	GPIO_InitStructure.GPIO_Pin = Trig_Pin;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(Trig_Port, &GPIO_InitStructure);
	GPIO_ResetBits(Trig_Port, Trig_Pin);  // 默认低电平

	// Echo - 输入浮空
	GPIO_InitStructure.GPIO_Pin = Echo_Pin;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
	GPIO_Init(Echo_Port, &GPIO_InitStructure);
}

uint16_t HCSR04_GetDistance(void)
{
	uint16_t time = 0;

	// 发送 Trig 脉冲
	GPIO_SetBits(Trig_Port, Trig_Pin);
	Delay_us(15);  // 最少 10us，高电平
	GPIO_ResetBits(Trig_Port, Trig_Pin);

	// 等待 Echo 上升沿（等待高电平开始）
	uint32_t timeout = 10000;  // 超时保护
	while (!GPIO_ReadInputDataBit(Echo_Port, Echo_Pin) && timeout--) Delay_us(1);
	if (timeout == 0) return 0xFFFF;  // 超时失败

	// 计时 Echo 高电平持续时间
	time = 0;
	while (GPIO_ReadInputDataBit(Echo_Port, Echo_Pin))
	{
		Delay_us(1);
		time++;
		if (time > 30000) break;  // 最长测距 5m
	}

	// time 单位：us，计算距离 = time * 声速(340m/s) / 2
	// 距离(mm) = time(us) × 0.034 / 2 ≈ time × 17 / 1000
	return (time * 17) / 100;  // 单位：mm
}
