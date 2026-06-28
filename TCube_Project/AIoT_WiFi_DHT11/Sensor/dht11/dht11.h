#ifndef __DS18B20_H
#define __DS18B20_H
#include "sys.h"
#include "stm32l4xx_hal.h"
#include "sensor_config.h"



#define DHT11_DATA_PORT GPIOC 
#define DHT11_DATA_PIN  GPIO_PIN_6 

//IO方向设置
#define DHT11_IO_IN()  {DHT11_DATA_PORT->MODER &=~(0x3<<6*2);}
#define DHT11_IO_OUT() {DHT11_DATA_PORT->MODER |= 0x01<<6*2;}

//IO操作函数											   
//#define	DHT11_DQ_OUT    PGout(11)//数据端口	
//#define	DHT11_DQ_IN     PGin(11) //数据端口	
#define	DHT11_DQ_OUT_RESET    HAL_GPIO_WritePin(DHT11_DATA_PORT, DHT11_DATA_PIN, GPIO_PIN_RESET)//数据端口	
#define	DHT11_DQ_OUT_SET    HAL_GPIO_WritePin(DHT11_DATA_PORT, DHT11_DATA_PIN, GPIO_PIN_SET)
#define	DHT11_DQ_IN     HAL_GPIO_ReadPin(DHT11_DATA_PORT,DHT11_DATA_PIN)//数据端口	
   	
u8 DHT11_Init(void);//初始化DHT11
u8 DHT11_Read_Data(u8 *temp,u8 *humi);//读取温湿度
u8 DHT11_Read_Byte(void);//读出一个字节
u8 DHT11_Read_Bit(void);//读出一个位
u8 DHT11_Check(void);//检测是否存在DHT11
void DHT11_Rst(void);//复位DHT11  




#endif
