#include "elrs.h"
#include <string.h>
#include <math.h>

/*--------------------------------------------------------------
   工具函数：保持原有
--------------------------------------------------------------*/
float float_Map(float input_value, float input_min, float input_max,
                float output_min, float output_max)
{
    float output_value;
    if (input_value < input_min)      output_value = output_min;
    else if (input_value > input_max) output_value = output_max;
    else
        output_value = output_min +
            (input_value - input_min) * (output_max - output_min) /
            (input_max - input_min);
    return output_value;
}

float float_Map_with_median(float input_value,
                            float input_min, float input_max,
                            float median,
                            float output_min, float output_max)
{
    float output_median = (output_max - output_min) / 2 + output_min;
    if (input_min >= input_max || output_min >= output_max ||
        median <= input_min || median >= input_max) return output_min;

    if (input_value < median)
        return float_Map(input_value, input_min, median,
                         output_min, output_median);
    else
        return float_Map(input_value, median, input_max,
                         output_median, output_max);
}

/*--------------------------------------------------------------
   变量区
--------------------------------------------------------------*/
uint8_t elrs_data_temp[MAX_FRAME_SIZE];
ELRS_Data elrs_data;

/*--------------------------------------------------------------
   初始化 USART2 + DMA1 Channel6  + IDLE中断
--------------------------------------------------------------*/
void ELRS_Init(void)
{
    /* 1. 使能时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_AFIO, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);

    /* 2. GPIO 配置 PA2(TX) PA3(RX) */
    GPIO_InitTypeDef gpio;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;

    gpio.GPIO_Pin   = GPIO_Pin_2;
    gpio.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOA, &gpio);

    gpio.GPIO_Pin   = GPIO_Pin_3;
    gpio.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &gpio);

    /* 3. USART2 配置 */
    USART_InitTypeDef usart;
    USART_StructInit(&usart);
    usart.USART_BaudRate            = 420000;    // ELRS 常用速率，可根据实际调整
    usart.USART_WordLength          = USART_WordLength_8b;
    usart.USART_StopBits            = USART_StopBits_1;
    usart.USART_Parity              = USART_Parity_No;
    usart.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    usart.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART2, &usart);

    /* 4. DMA 配置 */
    DMA_InitTypeDef dma;
    DMA_DeInit(DMA1_Channel6);
    dma.DMA_PeripheralBaseAddr = (uint32_t)&USART2->DR;
    dma.DMA_MemoryBaseAddr     = (uint32_t)elrs_data_temp;
    dma.DMA_DIR                = DMA_DIR_PeripheralSRC;
    dma.DMA_BufferSize         = MAX_FRAME_SIZE;
    dma.DMA_PeripheralInc      = DMA_PeripheralInc_Disable;
    dma.DMA_MemoryInc          = DMA_MemoryInc_Enable;
    dma.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
    dma.DMA_MemoryDataSize     = DMA_MemoryDataSize_Byte;
    dma.DMA_Mode               = DMA_Mode_Circular;
    dma.DMA_Priority           = DMA_Priority_High;
    dma.DMA_M2M                = DMA_M2M_Disable;
    DMA_Init(DMA1_Channel6, &dma);

    /* 5. 使能 DMA */
    DMA_Cmd(DMA1_Channel6, ENABLE);

    /* 6. USART DMA 接收 */
    USART_DMACmd(USART2, USART_DMAReq_Rx, ENABLE);

    /* 7. 使能 IDLE 中断 */
    USART_ITConfig(USART2, USART_IT_IDLE, ENABLE);

    /* 8. NVIC 配置 */
    NVIC_InitTypeDef nvic;
    nvic.NVIC_IRQChannel = USART2_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 0;
    nvic.NVIC_IRQChannelSubPriority        = 0;
    nvic.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&nvic);

    USART_Cmd(USART2, ENABLE);
}

/*--------------------------------------------------------------
   USART2 中断服务函数
   当接收到 IDLE 中断后计算 DMA 已接收数据长度并调用解析
--------------------------------------------------------------*/
void USART2_IRQHandler(void)
{
    if (USART_GetITStatus(USART2, USART_IT_IDLE) != RESET)
    {
        volatile uint32_t tmp; // 读 SR+DR 清中断
        tmp = USART2->SR;
        tmp = USART2->DR;
        (void)tmp;

        /* 计算接收长度 */
        uint16_t size = MAX_FRAME_SIZE - DMA_GetCurrDataCounter(DMA1_Channel6);

        DMA_Cmd(DMA1_Channel6, DISABLE); // 关闭 DMA 以便处理
        ELRS_UARTE_RxCallback(size);

        /* 重新配置 DMA */
        DMA_SetCurrDataCounter(DMA1_Channel6, MAX_FRAME_SIZE);
        DMA_Cmd(DMA1_Channel6, ENABLE);
    }
}

/*--------------------------------------------------------------
   数据解析函数：与原 HAL 版本一致
--------------------------------------------------------------*/
void ELRS_UARTE_RxCallback(uint16_t Size)
{
    /* Size 已由中断传入 */

    if (elrs_data_temp[0] == CRSF_ADDRESS_FLIGHT_CONTROLLER)
    {
        if (elrs_data_temp[2] == CRSF_FRAMETYPE_RC_CHANNELS_PACKED)
        {
            elrs_data.channels[0]  = ((uint16_t)elrs_data_temp[3] |
                                     ((uint16_t)elrs_data_temp[4] << 8)) & 0x07FF;
            elrs_data.channels[1]  = ((uint16_t)elrs_data_temp[4] >> 3 |
                                     ((uint16_t)elrs_data_temp[5] << 5)) & 0x07FF;
            elrs_data.channels[2]  = ((uint16_t)elrs_data_temp[5] >> 6 |
                                     ((uint16_t)elrs_data_temp[6] << 2) |
                                     ((uint16_t)elrs_data_temp[7] << 10)) & 0x07FF;
            elrs_data.channels[3]  = ((uint16_t)elrs_data_temp[7] >> 1 |
                                     ((uint16_t)elrs_data_temp[8] << 7)) & 0x07FF;
            elrs_data.channels[4]  = ((uint16_t)elrs_data_temp[8] >> 4 |
                                     ((uint16_t)elrs_data_temp[9] << 4)) & 0x07FF;
            elrs_data.channels[5]  = ((uint16_t)elrs_data_temp[9] >> 7 |
                                     ((uint16_t)elrs_data_temp[10] << 1) |
                                     ((uint16_t)elrs_data_temp[11] << 9)) & 0x07FF;
            elrs_data.channels[6]  = ((uint16_t)elrs_data_temp[11] >> 2 |
                                     ((uint16_t)elrs_data_temp[12] << 6)) & 0x07FF;
            elrs_data.channels[7]  = ((uint16_t)elrs_data_temp[12] >> 5 |
                                     ((uint16_t)elrs_data_temp[13] << 3)) & 0x07FF;
            elrs_data.channels[8]  = ((uint16_t)elrs_data_temp[14] |
                                     ((uint16_t)elrs_data_temp[15] << 8)) & 0x07FF;
            elrs_data.channels[9]  = ((uint16_t)elrs_data_temp[15] >> 3 |
                                     ((uint16_t)elrs_data_temp[16] << 5)) & 0x07FF;
            elrs_data.channels[10] = ((uint16_t)elrs_data_temp[16] >> 6 |
                                     ((uint16_t)elrs_data_temp[17] << 2) |
                                     ((uint16_t)elrs_data_temp[18] << 10)) & 0x07FF;
            elrs_data.channels[11] = ((uint16_t)elrs_data_temp[18] >> 1 |
                                     ((uint16_t)elrs_data_temp[19] << 7)) & 0x07FF;
            elrs_data.channels[12] = ((uint16_t)elrs_data_temp[19] >> 4 |
                                     ((uint16_t)elrs_data_temp[20] << 4)) & 0x07FF;
            elrs_data.channels[13] = ((uint16_t)elrs_data_temp[20] >> 7 |
                                     ((uint16_t)elrs_data_temp[21] << 1) |
                                     ((uint16_t)elrs_data_temp[22] << 9)) & 0x07FF;
            elrs_data.channels[14] = ((uint16_t)elrs_data_temp[22] >> 2 |
                                     ((uint16_t)elrs_data_temp[23] << 6)) & 0x07FF;
            elrs_data.channels[15] = ((uint16_t)elrs_data_temp[23] >> 5 |
                                     ((uint16_t)elrs_data_temp[24] << 3)) & 0x07FF;

            /* 映射到期望范围 */
            elrs_data.Left_X  = float_Map_with_median(elrs_data.channels[3],174,1808,992,-100,100);
            elrs_data.Left_Y  = float_Map_with_median(elrs_data.channels[2],174,1811,992,0,100);
            elrs_data.Right_X = float_Map_with_median(elrs_data.channels[0],174,1811,992,-100,100);
            elrs_data.Right_Y = float_Map_with_median(elrs_data.channels[1],174,1808,992,-100,100);
            elrs_data.S1      = float_Map_with_median(elrs_data.channels[8],191,1792,992,0,100);
            elrs_data.S2      = float_Map_with_median(elrs_data.channels[9],191,1792,992,0,100);

            elrs_data.A = elrs_data.channels[10] > 1000 ? 1 : 0;
            elrs_data.B = elrs_data.channels[5]  == 992 ? 1 : (elrs_data.channels[5]  == 1792 ? 2 : 0);
            elrs_data.C = elrs_data.channels[6]  == 992 ? 1 : (elrs_data.channels[6]  == 1792 ? 2 : 0);
            elrs_data.D = elrs_data.channels[11] > 1000 ? 1 : 0;
            elrs_data.E = elrs_data.channels[4]  == 992 ? 1 : (elrs_data.channels[4]  == 1792 ? 2 : 0);
            elrs_data.F = elrs_data.channels[7]  == 992 ? 1 : (elrs_data.channels[7]  == 1792 ? 2 : 0);
        }
        else if (elrs_data_temp[2] == CRSF_FRAMETYPE_LINK_STATISTICS)
        {
            elrs_data.uplink_RSSI_1       = elrs_data_temp[3];
            elrs_data.uplink_RSSI_2       = elrs_data_temp[4];
            elrs_data.uplink_Link_quality = elrs_data_temp[5];
            elrs_data.uplink_SNR          = elrs_data_temp[6];
            elrs_data.active_antenna      = elrs_data_temp[7];
            elrs_data.rf_Mode             = elrs_data_temp[8];
            elrs_data.uplink_TX_Power     = elrs_data_temp[9];
            elrs_data.downlink_RSSI       = elrs_data_temp[10];
            elrs_data.downlink_Link_quality=elrs_data_temp[11];
            elrs_data.downlink_SNR        = elrs_data_temp[12];
        }
        else if (elrs_data_temp[2] == CRSF_FRAMETYPE_HEARTBEAT)
        {
            elrs_data.heartbeat_counter   = elrs_data_temp[3];
        }
    }

    memset(elrs_data_temp, 0, sizeof(elrs_data_temp));
}
