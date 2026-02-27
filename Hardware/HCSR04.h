#ifndef __HCSR04_H
#define __HCSR04_H

#define Trig_Port 		GPIOA
#define Trig_Pin 		GPIO_Pin_12
#define Trig_RCC		RCC_APB2Periph_GPIOA

#define Echo_Port 		GPIOA
#define Echo_Pin 		GPIO_Pin_11
#define Echo_RCC		RCC_APB2Periph_GPIOA

void HCSR04_Init(void);
uint8_t HCSR04_Start(void);
uint16_t HCSR04_GetDistance(void);

#endif
