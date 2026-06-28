#ifndef __DRV_SERIAL__H__
#define __DRV_SERIAL__H__


#include "usart.h"
#include "tim.h"
#define SERIAL_BUF_MAX 1024 

typedef struct
{
	uint8_t rx_buff[SERIAL_BUF_MAX];
	uint8_t tx_buff[SERIAL_BUF_MAX];
	uint16_t rx_len;									
	uint8_t rx_data;                  
	uint8_t rx_flag;                   
	UART_HandleTypeDef 	*huartx;        
	TIM_HandleTypeDef 	*htimx; 
}drv_serial_typedef;


void drv_serial_init(drv_serial_typedef *serial,UART_HandleTypeDef *huart,TIM_HandleTypeDef *htim);
void drv_serial_start(drv_serial_typedef *serial);
void drv_serial_write(drv_serial_typedef *serial,uint8_t* buff,uint16_t len);
void drv_serial_write_nolen(drv_serial_typedef *serial, uint8_t * buff);
void drv_serical_printf(drv_serial_typedef *serial,char* fmt,...);
int drv_serial_read(drv_serial_typedef *serial, uint8_t * buff);
void drv_serial_Ihandle(drv_serial_typedef * drv_serial_t,UART_HandleTypeDef *huart);
void drv_serialtim_Ihandle(drv_serial_typedef *drv_serial_t,TIM_HandleTypeDef *htim);
uint8_t send_cmd_check(drv_serial_typedef *drv_serial_t,uint8_t *cmd,uint8_t *ack,uint16_t waittime,uint8_t max_cnt,int endebug);

#endif
