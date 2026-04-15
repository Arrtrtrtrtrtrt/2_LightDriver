#ifndef __DHT11_H
#define __DHT11_H 

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "sys.h"   

////IO操作函数											   
#define	DHT11_DQ_OUT PAout(7) //数据端口	PA7 
#define	DHT11_DQ_IN  PAin(7)  //数据端口	PA7

#define DHT11_GPIO_PORT    	GPIOA			              //GPIO端口
// #define DHT11_GPIO_CLK 	    RCC_APB2Periph_GPIOA		//GPIO端口时钟
#define DHT11_GPIO_PIN		GPIO_PIN_7			        //连接到SCL时钟线的GPIO

uint8_t DHT11_Init(void);//初始化DHT11
uint8_t DHT11_Read_Data(uint8_t *temp,uint8_t *humi);//读取温湿度
uint8_t DHT11_Read_Byte(void);//读出一个字节
uint8_t DHT11_Read_Bit(void);//读出一个位
uint8_t DHT11_Check(void);//检测是否存在DHT11
void DHT11_Rst(void);//复位DHT11    

#ifdef __cplusplus
}
#endif

#endif

















