#include "BH1750.h"
#include "delay.h"

/**
**  IIC初始化
**/
void BH1750_IIC_Init(void)
{
	IIC_SCL_H();
	IIC_SDA_H();
}

/**
**  设置SDA为输出
**/
void SDA_OUT(void)
{
	GPIO_InitTypeDef BH1750_GPIO_Struct = {0};
	BH1750_GPIO_Struct.Pin = BH1750_SDA_PIN;
	BH1750_GPIO_Struct.Mode = GPIO_MODE_OUTPUT_PP;
	BH1750_GPIO_Struct.Speed = GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(BH1750_GPIO_PORT, &BH1750_GPIO_Struct);
}


/**
**  设置SDA为输入
**/
void SDA_IN(void)
{
	GPIO_InitTypeDef BH1750_GPIO_Struct = {0};
	BH1750_GPIO_Struct.Pin = BH1750_SDA_PIN;
	BH1750_GPIO_Struct.Mode = GPIO_MODE_INPUT;
	BH1750_GPIO_Struct.Speed = GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(BH1750_GPIO_PORT, &BH1750_GPIO_Struct);
}


void Single_Write_BH1750(uchar REG_Address)
{
	BH1750_IIC_Start();                  //起始信号
	BH1750_IIC_Send_Byte(BHAddWrite);   //发送设备地址+写信号
	BH1750_IIC_Send_Byte(REG_Address);    //内部寄存器地址，
	//BH1750_SendByte(REG_data); 	//内部寄存器数据，
	BH1750_IIC_Stop();                   //发送停止信号
}

void BH1750_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure = {0};
	__HAL_RCC_GPIOB_CLK_ENABLE();
	GPIO_InitStructure.Pin = BH1750_SCL_PIN|BH1750_SDA_PIN;
	GPIO_InitStructure.Mode = GPIO_MODE_OUTPUT_OD;
	GPIO_InitStructure.Pull = GPIO_PULLUP;
	GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(BH1750_GPIO_PORT, &GPIO_InitStructure);
	HAL_GPIO_WritePin(BH1750_GPIO_PORT, BH1750_SCL_PIN|BH1750_SDA_PIN, GPIO_PIN_SET);
	
	//Single_Write_BH1750(0x01);
	bh_data_send(BHPowOn);  //BH1750上电
	bh_data_send(BHReset);	//BH1750复位
	bh_data_send(BHModeH2); //BH1750写入测量模式：选择的是分辨率是4lx，测量时间是16ms的
}

//产生IIC起始信号
void BH1750_IIC_Start(void)
{
	SDA_OUT();     //sda线输出
	IIC_SDA_H();
	IIC_SCL_H();
	Delay_us(4);
 	IIC_SDA_L();//START:when CLK is high, DATA change form high to low 
	Delay_us(4);
	IIC_SCL_L();//钳住I2C总线，准备发送或接收数据 
}	  
//产生IIC停止信号
void BH1750_IIC_Stop(void)
{
	SDA_OUT();//sda线输出
	IIC_SCL_L();
	IIC_SDA_L();
	IIC_SCL_H();//STOP:when CLK is high, DATA change form low to high
 	Delay_us(4);
	IIC_SDA_H();//发送I2C总线结束信号
	Delay_us(4);							   	
}
//等待应答信号到来
//返回值：1，接收应答失败
//        0，接收应答成功
uint8_t BH1750_IIC_Wait_Ack(void)
{
	uint8_t ucErrTime=0;
	SDA_IN();      //SDA设置为输入  
	IIC_SDA_H();Delay_us(1);	   
	IIC_SCL_H();Delay_us(1);	 
	while(HAL_GPIO_ReadPin(BH1750_GPIO_PORT, BH1750_SDA_PIN))
	{
		ucErrTime++;
		if(ucErrTime>250)
		{
			BH1750_IIC_Stop();
			return 1;
		}
	}
	IIC_SCL_L();//时钟输出0 	   
	return 0;  
} 
//产生ACK应答
void BH1750_IIC_Ack(void)
{
	IIC_SCL_L();
	SDA_OUT();
	IIC_SDA_L();
	Delay_us(2);
	IIC_SCL_H();  //在SCL高电平期间保持SDA=0
	Delay_us(2);
	IIC_SCL_L();
}
//不产生ACK应答		    
void BH1750_IIC_NAck(void)
{
	IIC_SCL_L();
	SDA_OUT();
	IIC_SDA_H();
	Delay_us(2);
	IIC_SCL_H();  //在SCL高电平期间保持SDA=1
	Delay_us(2);
	IIC_SCL_L();
}					 				     
//IIC发送一个字节
//返回从机有无应答
//1，有应答
//0，无应答			  
void BH1750_IIC_Send_Byte(uint8_t txd)
{                        
  uint8_t t;   
	SDA_OUT(); 	    
  IIC_SCL_L();//拉低时钟开始数据传输
  for(t=0;t<8;t++)
  {              
    //IIC_SDA=(txd&0x80)>>7;
		if((txd&0x80)>>7)
			IIC_SDA_H();
		else
			IIC_SDA_L();
		txd<<=1; 	  
		Delay_us(2);   //对TEA5767这三个延时都是必须的
		IIC_SCL_H();
		Delay_us(2); 
		IIC_SCL_L();	
		Delay_us(2);
  }	 
} 	    
//读1个字节，ack=1时，发送ACK，ack=0，发送nACK   
uint8_t BH1750_IIC_Read_Byte(unsigned char ack)
{
	unsigned char i,receive=0;
	SDA_IN();//SDA设置为输入
  for(i=0;i<8;i++ )
	{
    IIC_SCL_L(); 
    Delay_us(2);
		IIC_SCL_H();
    receive<<=1;
	    if(HAL_GPIO_ReadPin(BH1750_GPIO_PORT, BH1750_SDA_PIN))receive++;   
		Delay_us(1); 
  }					 
  if (!ack)
    BH1750_IIC_NAck();//发送nACK
  else
    BH1750_IIC_Ack(); //发送ACK   
  return receive;
}

/*************************************************************************************/
void bh_data_send(uint8_t command)
{
  do{
  BH1750_IIC_Start();                      //iic起始信号
  BH1750_IIC_Send_Byte(BHAddWrite);        //发送器件地址
  }while(BH1750_IIC_Wait_Ack());           //等待从机应答
  BH1750_IIC_Send_Byte(command);           //发送指令
  BH1750_IIC_Wait_Ack();                   //等待从机应答
  BH1750_IIC_Stop();                       //iic停止信号
}

uint16_t bh_data_read(void)
{
	uint16_t buf;
	BH1750_IIC_Start();                       //iic起始信号
	BH1750_IIC_Send_Byte(BHAddRead);          //发送器件地址+读标志位
	BH1750_IIC_Wait_Ack();                    //等待从机应答
	buf=BH1750_IIC_Read_Byte(1);              //读取数据
	buf=buf<<8;                       			  //读取并保存高八位数据
	buf+=0x00ff&BH1750_IIC_Read_Byte(0);      //读取并保存第八位数据
	BH1750_IIC_Stop();                        //发送停止信号 
	return buf; 
}

