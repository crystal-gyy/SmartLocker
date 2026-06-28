/*
 * @Author: hao
 * @Date: 2022-11-04 09:25:31
 * @LastEditors: hao
 * @LastEditTime: 2022-11-04 09:58:58
 * @FilePath: \smart_home_tbox\Communication\comm_port.c
 * @Description: communication module port
 */




#include "comm_port.h"

UsartRx_Data NetRx = {//ÍøÂç´®¿ÚÉèÖÃ
                          .huart = &huart3,
                          .RxBuffer = {0},
                          .OverFlag = 0,
                          .RxByte = 0,
                          .Len = 0,
                          .RxFlag = 0
                         };



/**
 * @description: Serial port redirection
 * @param {int} ch
 * @param {FILE*} f
 * @return {*}
 */
 #include "stdio.h"
int fputc(int ch,FILE* f)
{
	HAL_UART_Transmit(&huart2,(uint8_t*)&ch,1,0xFFFF);
	return ch;
}


drv_serial_typedef serial_wireless;




void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if(huart == NetRx.huart)
     {   

         NetRx.RxFlag = 1;
         NetRx.RxBuffer[NetRx.Len++ % RxMaxSize] = NetRx.RxByte;

         HAL_UART_Receive_IT(NetRx.huart, &NetRx.RxByte, 1);
     }
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    static uint16_t lastReceiveLen = 0;

    if(htim->Instance == TIM6)   //10ms
    {
        if(NetRx.RxFlag == 1)
        {   
            if((lastReceiveLen != 0) && (NetRx.Len == lastReceiveLen))
            {
                lastReceiveLen = 0;
                NetRx.OverFlag = 1;
                NetRx.RxFlag = 0;
            }
            
            if(NetRx.RxFlag != 0)
            {
                lastReceiveLen = NetRx.Len; 
            }
        }
    }

}