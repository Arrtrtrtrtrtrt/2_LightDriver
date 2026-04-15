#include "SGP30.h"
#include "delay.h"
#include "usart.h"

void SGP30_SDA_OUT(void)
{
	GPIO_InitTypeDef GPIO_InitStruct;
  	GPIO_InitStruct.Pin = SGP30_SDA_PIN;	
  	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;       
  	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  	HAL_GPIO_Init(SGP30_GPIO_PORT, &GPIO_InitStruct);
}

void SGP30_SDA_IN(void)
{
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_InitStruct.Pin = SGP30_SDA_PIN; 
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT; 
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM; 
	HAL_GPIO_Init(SGP30_GPIO_PORT, &GPIO_InitStruct);
}

//产生IIC起始信号
void SGP30_IIC_Start(void)
{
	SGP30_SDA_OUT();     	//sda线输出
	SGP30_SDA_DATA(1);	
	SGP30_SCL_OUT(1);  	  
	Delay_us(20);
	SGP30_SDA_DATA(0);	//START:when CLK is high,DATA change form high to low 
	Delay_us(20);
	SGP30_SCL_OUT(0); 	//钳住I2C总线，准备发送或接收数据 
}	
  
//产生IIC停止信号
void SGP30_IIC_Stop(void)
{
	SGP30_SDA_OUT();		//sda线输出
	SGP30_SCL_OUT(0);  
	SGP30_SDA_DATA(0);	//STOP:when CLK is high DATA change form low to high
 	Delay_us(20);
 	SGP30_SCL_OUT(1);  
	SGP30_SDA_DATA(1);	//发送I2C总线结束信号
	Delay_us(20);
}  

//等待应答信号到来
//返回值：1，接收应答失败
//        0，接收应答成功
uint8_t SGP30_IIC_Wait_Ack(void)
{
	uint8_t ucErrTime=0;
	SGP30_SDA_IN();      		//SDA设置为输入  
	SGP30_SDA_DATA(1);
	Delay_us(10);
	SGP30_SCL_OUT(1);  	   
	Delay_us(10);
	while(SGP30_SDA_IO_IN)
	{
		ucErrTime++;
		if(ucErrTime>250)
		{
			HAL_UART_Transmit(&huart1, (uint8_t*)"no ack!\r\n", 9, 1000);
			SGP30_IIC_Stop();
			return 1;
		}
	}
	SGP30_SCL_OUT(0);  		//时钟输出0 	
	return 0;  
} 

//产生ACK应答
void SGP30_IIC_Ack(void)
{
	SGP30_SCL_OUT(0);  	
	SGP30_SDA_OUT();
	SGP30_SDA_DATA(0);
	Delay_us(20);
	SGP30_SCL_OUT(1); 
	Delay_us(20);
	SGP30_SCL_OUT(0); 
} 

//不产生ACK应答		    
void SGP30_IIC_NAck(void)
{
	SGP30_SCL_OUT(0); 
	SGP30_SDA_OUT();
	SGP30_SDA_DATA(1);
	Delay_us(20);
	SGP30_SCL_OUT(1); 
	Delay_us(20);
	SGP30_SCL_OUT(0); 
}		
			 				     
//IIC发送一个字节
//返回从机有无应答
//1，有应答
//0，无应答			  
void SGP30_IIC_Send_Byte(uint8_t txd)
{                        
    uint8_t t;   
	SGP30_SDA_OUT(); 
	SGP30_SCL_OUT(0); 	    	//拉低时钟开始数据传输
    for(t=0;t<8;t++)
    {              
		if((txd&0x80)>>7)
			SGP30_SDA_DATA(1); 
		else
			SGP30_SDA_DATA(0); 
		txd<<=1; 	  
		Delay_us(20);   
		SGP30_SCL_OUT(1); 
		Delay_us(20); 
		SGP30_SCL_OUT(0); 	
		Delay_us(20);
    }	
	Delay_us(20);
		
} 	    

//读1个字节，ack=1时，发送ACK，ack=0，发送nACK   
uint16_t SGP30_IIC_Read_Byte(uint8_t ack)
{
	uint8_t i;
	uint16_t receive=0;
	SGP30_SDA_IN();//SDA设置为输入
    for(i=0;i<8;i++ )
	{
        SGP30_SCL_OUT(0);  
        Delay_us(20);
        SGP30_SCL_OUT(1); 
        receive<<=1;
        if(SGP30_SDA_IO_IN)	
			receive++;   
		Delay_us(20); 
		//printf("%d,%d ",i,receive);
    }		
		//printf("\n");
    if (!ack)
        SGP30_IIC_NAck();//发送nACK
    else
        SGP30_IIC_Ack(); //发送ACK   
    return receive;
}

//初始化SGP30
void SGP30_Init(void)
{
	SGP30_ad_write(0x20,0x03);
//	SGP30_ad_write(0x20,0x61);
//	SGP30_ad_write(0x01,0x00);
}

void SGP30_ad_write(uint8_t a, uint8_t b)
{
  	SGP30_IIC_Start();
  	SGP30_IIC_Send_Byte(SGP30_write); //发送器件地址+写指令
	SGP30_IIC_Wait_Ack();
  	SGP30_IIC_Send_Byte(a);		//发送控制字节
	SGP30_IIC_Wait_Ack();
	SGP30_IIC_Send_Byte(b);
	SGP30_IIC_Wait_Ack();
	SGP30_IIC_Stop();
	Delay_ms(100);
}

uint32_t SGP30_ad_read(void)
{
  	uint32_t dat;
	uint8_t crc;
  	SGP30_IIC_Start();
  	SGP30_IIC_Send_Byte(SGP30_read); //发送器件地址+读指令
	SGP30_IIC_Wait_Ack();
  	dat = SGP30_IIC_Read_Byte(1);
	dat <<= 8;
	dat += SGP30_IIC_Read_Byte(1);
	crc = SGP30_IIC_Read_Byte(1); //crc数据，舍去
	crc = crc;  //为了不出现编译警告
	dat <<= 8;
	dat += SGP30_IIC_Read_Byte(1);
	dat <<= 8;
	dat += SGP30_IIC_Read_Byte(0);
  	SGP30_IIC_Stop();
  	return(dat);
}



