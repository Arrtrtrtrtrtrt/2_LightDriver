/**
 ****************************************************************************************************
 * @file        LoRa.c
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

#include "LoRa.h"
#include "atk_mw1278d.h"
#include "atk_mw1278d_uart.h"

/* ATK-MW1278D模块配置参数定义 */
#define DEMO_ADDR       2                               /* 设备地址 */
#define DEMO_WLRATE     ATK_MW1278D_WLRATE_19K2         /* 空中速率 */
#define DEMO_CHANNEL    20                               /* 信道 */
#define DEMO_TPOWER     ATK_MW1278D_TPOWER_20DBM        /* 发射功率 */
#define DEMO_WORKMODE   ATK_MW1278D_WORKMODE_NORMAL     /* 工作模式 */
#define DEMO_TMODE      ATK_MW1278D_TMODE_TT            /* 发射模式 */
#define DEMO_WLTIME     ATK_MW1278D_WLTIME_1S           /* 休眠时间 */
#define DEMO_UARTRATE   ATK_MW1278D_UARTRATE_115200BPS  /* UART通讯波特率 */
#define DEMO_UARTPARI   ATK_MW1278D_UARTPARI_NONE       /* UART通讯校验位 */

/**
 * @brief       初始化 LoRa 模块并下发参数
 * @param       无
 * @retval      ATK_MW1278D_EOK   : 成功
 *              ATK_MW1278D_ERROR : 失败
 */
uint8_t LoRa_Init(void)
{
    uint8_t ret;

    ret = atk_mw1278d_init(115200);
    if (ret != ATK_MW1278D_EOK)
    {
        return ATK_MW1278D_ERROR;
    }

    atk_mw1278d_enter_config();
    ret  = atk_mw1278d_addr_config(DEMO_ADDR);
    ret += atk_mw1278d_wlrate_channel_config(DEMO_WLRATE, DEMO_CHANNEL);
    ret += atk_mw1278d_tpower_config(DEMO_TPOWER);
    ret += atk_mw1278d_workmode_config(DEMO_WORKMODE);
    ret += atk_mw1278d_tmode_config(DEMO_TMODE);
    ret += atk_mw1278d_wltime_config(DEMO_WLTIME);
    ret += atk_mw1278d_uart_config(DEMO_UARTRATE, DEMO_UARTPARI);
    atk_mw1278d_exit_config();

    if (ret != ATK_MW1278D_EOK)
    {
        return ATK_MW1278D_ERROR;
    }

    atk_mw1278d_uart_rx_restart();
    return ATK_MW1278D_EOK;
}

/**
 * @brief       通过 LoRa 发送字符串
 * @param       str: 待发送字符串（必须以'\0'结尾）
 * @retval      ATK_MW1278D_EOK   : 成功
 *              ATK_MW1278D_EBUSY : 模块忙
 *              ATK_MW1278D_EINVAL: 参数错误
 */
uint8_t LoRa_SendString(const char *str)
{
    if (str == NULL)
    {
        return ATK_MW1278D_EINVAL;
    }

    if (atk_mw1278d_free() == ATK_MW1278D_EBUSY)
    {
        return ATK_MW1278D_EBUSY;
    }

    atk_mw1278d_uart_printf("%s", (char *)str);
    return ATK_MW1278D_EOK;
}

/**
 * @brief       获取 LoRa 接收到的一帧数据
 * @param       无
 * @retval      NULL: 未接收到完整帧
 *              其他: 帧数据首地址
 */
uint8_t *LoRa_GetRxFrame(void)
{
    return atk_mw1278d_uart_rx_get_frame();
}

/**
 * @brief       重新开始 LoRa 接收
 * @param       无
 * @retval      无
 */
void LoRa_RestartRx(void)
{
    atk_mw1278d_uart_rx_restart();
}
