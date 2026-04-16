/**
 ****************************************************************************************************
 * @file        LoRa.h
 * @author      正点原子团队(ALIENTEK)
 * @version     V1.0
 * @date        2024-01-28
 * @brief       LoRa(MW1278D)应用层接口
 * @license     Copyright (c) 2020-2032, 广州市星翼电子科技有限公司
 ****************************************************************************************************
 * @attention
 *
 * 实验平台:正点原子 STM32F103开发板
 * 在线视频:www.yuanzige.com
 * 技术论坛:www.openedv.com
 * 公司网址:www.alientek.com
 * 购买地址:openedv.taobao.com
 *
 ****************************************************************************************************
 */

#ifndef __LORA_H
#define __LORA_H

#include "atk_mw1278d.h"

uint8_t LoRa_Init(void);
uint8_t LoRa_SendString(const char *str);
uint8_t *LoRa_GetRxFrame(void);
void LoRa_RestartRx(void);

#endif
