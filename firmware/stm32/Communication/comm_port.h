#ifndef __COMM_PORT_H__
#define __COMM_PORT_H__

#include "drv_serial.h"
#include "stdlib.h"
#include "string.h"


#define RxMaxSize 1024// 接收区大小

typedef struct {
  UART_HandleTypeDef *huart;//设备串口号
  uint8_t RxBuffer[RxMaxSize];//接收区
  uint8_t OverFlag;//是否接收完成
  uint8_t RxByte;//接收字节
  uint16_t Len;//数据长度
  uint8_t RxFlag;//接收标志   
}UsartRx_Data;//串口设置结构体


extern UsartRx_Data NetRx;

extern drv_serial_typedef serial_wireless;

#endif
