#include "delay.h"

/**
 * @brief  微秒延时
 * @param  us: 延时的微秒数
 * @retval 无
 */
void Delay_us(uint32_t us)
{
    uint32_t temp;
    SysTick->LOAD = SystemCoreClock / 1000000 * us;  /* 设置重装值 */
    SysTick->VAL = 0x00;                              /* 清空计数器 */
    SysTick->CTRL = 0x00000005;                       /* 时钟源为 HCLK，启动计数器 */
    
    do
    {
        temp = SysTick->CTRL;
    }
    while((temp & 0x01) && !(temp & (1 << 16)));      /* 等待计数到 0 */
    
    SysTick->CTRL = 0x00000005;                       /* 关闭计数器 */
}

/**
 * @brief  毫秒延时
 * @param  ms: 延时的毫秒数
 * @retval 无
 */
void Delay_ms(uint32_t ms)
{
    while(ms--)
    {
        Delay_us(1000);
    }
}

/**
 * @brief  秒延时
 * @param  s: 延时的秒数
 * @retval 无
 */
void Delay_s(uint32_t s)
{
    while(s--)
    {
        Delay_ms(1000);
    }
}

