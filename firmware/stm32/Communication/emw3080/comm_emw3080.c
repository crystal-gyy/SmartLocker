#include "emw3080/comm_emw3080.h"
#include "tool.h"
#include "sign_api.h"
#include "delay/delay.h"
#include <stdio.h>
//#include "gui/gui.h"
//#include "lcd_1_3/tftlcd.h"
/**
  * @brief  退出透传
	* @param
  * @note   
	*/
//网络发送
void NetModuleSendData(const uint8_t *pData, uint16_t Size)
{
    HAL_UART_Transmit(NetRx.huart, pData, Size, 0xFFFF);
}


//向网络模块发送AT指令，并作返回值确认
uint8_t NET_CMD_Send(char cmd[], char ack[], char ack2[], uint32_t timeout)
{
  uint32_t SendTime = 0;
  uint16_t retimes = 0;
  uint16_t getdataflag = 0, getdatatime = 0, tempYear = 0;
  int csq = 0;
  //清空串口缓存
 
  NetRx.Len = 0;
  NetRx.OverFlag = 0;

  if(cmd != NULL)
  {
    //像模块发送指令 
    NetModuleSendData((uint8_t *)cmd, strlen(cmd));  
  }
  while(1)
  { 
    //等待模块数据返回
    if(NetRx.OverFlag)
    {
      //添加数据结尾
      NetRx.RxBuffer[NetRx.Len] = '\0';
      printf("%s", NetRx.RxBuffer);
      getdataflag = 1;
      getdatatime = 0;
      //如果不需要确认数据则直接跳出循环
      if(ack == NULL && ack2 == NULL)
      {
        break;
      }
      if(strstr((char *)(NetRx.RxBuffer), ack) != NULL)//判断是否与ack1相同
      {       
        break;
      }
      else if(strstr((char *)(NetRx.RxBuffer), ack2) != NULL)//判断是否与ack2相同
      {
     
        break;
      }
      else if(strstr((char *)(NetRx.RxBuffer), "+QIURC: \"closed\""))//判断返回是否是断网
      {
        //清空串口缓存
        //nowDP.DP.NET_Error_Code[QMTSTAT] = 2;
        NetRx.Len = 0;
        NetRx.OverFlag = 0;
        //返回失败
        return 0;
      }
      else if(strstr((char *)(NetRx.RxBuffer), "ERROR"))//如果是系统AT指令，且返回不属于上述情况
      {    
        if(retimes >= 5)//如果重发/重启次数超过5次
        {
          //nowDP.DP.NET_Error_Code[nowCMD] = 2;
          //返回失败
          return 0;
        }
        HAL_Delay(1000);
        //如果重发次数没有超过5次，则重新发送指令
        NetModuleSendData((uint8_t *)cmd, strlen(cmd)); 
        SendTime = 0;
        retimes++;
        getdataflag = 0;
        getdatatime = 0;
      }
      //清空串口缓存
      NetRx.Len = 0;
      NetRx.OverFlag = 0;
    }
    else
    {
      SendTime = (SendTime + 1) % timeout;
      //清空串口缓存
//      NetRx.Len = 0;
//      NetRx.OverFlag = 0;
      //如果指令超时
      if(SendTime == 0 && cmd != NULL)
      {
        //如果重发/重启次数超过5次
        if(retimes >= 5)
        {
          //nowDP.DP.NET_Error_Code[nowCMD] = 1;
          //返回失败
          return 0;
        }
        //如果重发次数没有超过5次，则重新发送指令
        NetModuleSendData((uint8_t *)cmd, strlen(cmd)); 
        retimes++;
        getdataflag = 0;
        getdatatime = 0;
      }
      else if(SendTime == 0 && cmd == NULL)//如果开机超时
      {
        //如果重发/重启次数超过5次
        if(retimes >= 5)
        {
          //nowDP.DP.NET_Error_Code[nowCMD] = 1;
          //返回失败
          return 0;
        }
        retimes++;
        getdataflag = 0;
        getdatatime = 0;
      }
    }
    if(getdataflag)
    {
      if(getdatatime >= 5000)
      {
        if(retimes >= 5)//如果重发/重启次数超过5次
        {
          //nowDP.DP.NET_Error_Code[nowCMD] = 2;
          //返回失败
          return 0;
        }
        //如果重发次数没有超过5次，则重新发送指令
        NetModuleSendData((uint8_t *)cmd, strlen(cmd)); 
        SendTime = 0;
        retimes++;
        getdataflag = 0;
        getdatatime = 0;
        
      }
      getdatatime++;
    }
    HAL_Delay(1);
  }
  //清空串口缓存
  NetRx.Len = 0;
  NetRx.OverFlag = 0;
  return 1;
}

int wifi_init(drv_serial_typedef *serial)
{
    char buff[512] = {0};

    for(uint8_t i=0;i<2;i++)
    {
        sprintf(buff, "AT\r\n");
        printf("%s", buff);
        if(!NET_CMD_Send(buff, "OK", NULL, 300))
        {
            memset(buff, 0x00, 512);
            sprintf(buff, "+++");
            printf("%s", buff);
            NetModuleSendData((uint8_t *)buff, strlen(buff)); 
            memset(buff, 0x00, 512);
            HAL_Delay(500);
        }
        else
        {
            printf("Check Wi-Fi module OK\r\n");
            return 0;
        }
    }
        printf("Check Wi-Fi module Error\r\n");
    return 1;
}

int wifi_link_router(drv_serial_typedef *serial,char *account,char *password)
{
	char buff[512] = {0};
    
    sprintf(buff, "AT+WJAPQ\r\n");
    printf("%s", buff);
    if(!NET_CMD_Send(buff, "OK", NULL, 3000)) return 1;
    memset(buff, 0, 512);
    
	sprintf(buff,"AT+WJAP=%s,%s\r\n",account,password);
    printf("%s", buff);
    if(!NET_CMD_Send(buff, "OK", NULL, 3000)) return 2;
    memset(buff, 0, 512);
    
	HAL_Delay(2000);
   //AT+WJAPS //查询状态+WJAPS:STATION_UP
    sprintf(buff,"AT+WJAPS\r\n");
    printf("%s", buff);
    if(!NET_CMD_Send(buff, "STATION_UP", NULL, 3000)) { printf("Abnormal connection....!!!\r\n ");  return 3;}


	printf("wifi module link router Success\r\n");
	return 0;
}


int wifi_link_aliyun(drv_serial_typedef *serial,char *ip,int port,char *clientid,char *username,char *password)
{
	char buff[512] = {0};
    
    sprintf(buff, "AT+MQTTCLOSE\r\n");
    printf("%s", buff);
    if(!NET_CMD_Send(buff, "OK", "ERROR", 3000)) return 1;
    memset(buff, 0, 512);
    
    sprintf(buff, "AT+MQTTCID=%s\r\n", clientid);
    printf("%s", buff);
    if(!NET_CMD_Send(buff, "OK", NULL, 3000)) return 2;
    memset(buff, 0, 512);
   
    sprintf(buff, "AT+MQTTAUTH=%s,%s\r\n", username, password);
    printf("%s", buff);
    if(!NET_CMD_Send(buff, "OK", NULL, 3000)) return 3;
    memset(buff, 0, 512);
    
    sprintf(buff, "AT+MQTTSOCK=%s,%d\r\n", ip, port);
    printf("%s", buff);
    if(!NET_CMD_Send(buff, "OK", NULL, 3000)) return 4;
    memset(buff, 0, 512);
    
    sprintf(buff, "AT+MQTTCAVERIFY=OFF,OFF\r\n");
    printf("%s", buff);
    if(!NET_CMD_Send(buff, "OK", NULL, 3000)) return 5;
    memset(buff, 0, 512);
     
    sprintf(buff, "AT+MQTTSSL=OFF\r\n");
    printf("%s", buff);
    if(!NET_CMD_Send(buff, "OK", NULL, 3000)) return 6;
    memset(buff, 0, 512);
    
    sprintf(buff, "AT+MQTTRECONN=OFF\r\n");
    printf("%s", buff);
    if(!NET_CMD_Send(buff, "OK", NULL, 3000)) return 7;
    memset(buff, 0, 512);
    
    sprintf(buff, "AT+MQTTAUTOSTART=OFF\r\n");
    printf("%s", buff);
    if(!NET_CMD_Send(buff, "OK", NULL, 3000)) return 8;
    memset(buff, 0, 512);
    
    sprintf(buff, "AT+MQTTSTART\r\n");
    printf("%s", buff);
    if(!NET_CMD_Send(buff, "CONNECT", NULL, 3000)) return 9;
    memset(buff, 0, 512);
    
    printf("Link the onenet success\r\n");
    
    
	return 0;
}

int comm_wifi_aliyun_property_topic_post(drv_serial_typedef *serial,char *productkey,char *devicename,char *post,int len)
{
	char temp_buff[128]={0};
	int Qos=1;
	memset(temp_buff,0,sizeof(temp_buff));
	sprintf(temp_buff,"AT+MQTTPUB=/sys/%s/%s/thing/event/property/post,%d\r\n",productkey,devicename,Qos);
	if(send_cmd_check(serial,(uint8_t *)temp_buff,(uint8_t*)"OK",100,1,1)){ printf("debug-> set pub topic error\r\n");}
	memset(temp_buff,0,sizeof(temp_buff));
	sprintf(temp_buff,"AT+MQTTSEND=%d\r",len);    
	if(send_cmd_check(serial,(uint8_t *)temp_buff,(uint8_t*)">",100,1,1)){return 1;}
	//HAL_UART_Transmit(&drv_huart,(uint8_t *)publish_buff,len+1,0x1000);
	drv_serial_write(serial,(uint8_t *)post,len);
	return 0;
}
int comm_wifi_aliyun_property_topic_only_set(drv_serial_typedef *serial,char *productkey,char *devicename)
{
	char buff[512]={0};
	int Qos=1;
    
   sprintf(buff, "AT+MQTTPUB=$sys/%s/%s/thing/property/post,%d\r\n", productkey, devicename, Qos);
    printf("%s", buff);
    if(!NET_CMD_Send(buff, "OK", NULL, 3000)) {printf("onenet set pub topic error\r\n");return 1;}
    memset(buff, 0, 512);
    
    
    printf("onenet set pub topic success\r\n");
   
	return 0;
}

int comm_wifi_aliyun_property_topic_only_send(drv_serial_typedef *serial,char *productkey,char *devicename,char *post,int len)
{
	char buff[512]={0};
	int Qos=1;
 
    sprintf(buff, "AT+MQTTSEND=%d\r", len);
    printf("%s", buff);
    if(!NET_CMD_Send(buff, ">", NULL, 3000)) { printf("> Not found"); return 1;}
    memset(buff, 0, 512);
    
    if(!NET_CMD_Send(post, "SUCCESS", NULL, 3000)) { printf("send fail\r\n"); return 2;}
    
	return 0;
    
}
int comm_wifi_aliyun_subscribe_topic(drv_serial_typedef *serial,char *productkey,char *devicename)
{
	char buff[512]={0};
	int id=0,Qos=1;
    
    
    sprintf(buff, "AT+MQTTSUB=%d,$sys/%s/%s/thing/property/set,%d\r\n", id, productkey, devicename, Qos);
    printf("%s", buff);
    if(!NET_CMD_Send(buff, "OK", NULL, 3000)) {printf("onenet mqtt topic subscribe error\r\n");return 1;}
    memset(buff, 0, 512);
    
    
    

    printf("onenet subscribe success\r\n");
    
	return 0;
}

char *aliyun_clientid_trans(char *clientid,char *clientid_emw3080)
{
	char clientid_trans[256];
	char *p_str=NULL;
	memset(clientid_trans,0,sizeof(clientid_trans));
	strncpy(clientid_trans,clientid,strlen(clientid));
	p_str =strstr(clientid_trans,",");
	while(p_str)
	{
		insert(clientid_trans,"\\",p_str-clientid_trans);
		p_str =strstr(p_str+3,",");
	}
	strncpy(clientid_emw3080,clientid_trans,strlen(clientid_trans));
	
	return clientid_emw3080;
}

int wifi_set_mode_ap(drv_serial_typedef *serial,char *ssid,char *pwd)
{
	uint8_t wifi_buff[50];
	memset(wifi_buff,0,50);
	if(send_cmd_check(serial,(uint8_t *)"AT+WJAPQ\r\n",(uint8_t*)"OK",200,1,0)){}
	HAL_Delay(200);
	if(send_cmd_check(serial,(uint8_t *)"AT+WSAPQ\r\n",(uint8_t*)"OK",200,1,0)){}
	if(send_cmd_check(serial,(uint8_t *)"AT+CIPSTOP=0\r\n",(uint8_t*)"OK",200,1,0)){}
	HAL_Delay(500);
	sprintf((char *)wifi_buff,"AT+WSAP=%s,%s\r\n",ssid,pwd);
	if(send_cmd_check(serial,wifi_buff,(uint8_t*)"OK",2000,5,1))return 1;
	HAL_Delay(500);
	if(send_cmd_check(serial,(uint8_t*)"AT+CIPSTART=0,tcp_server,8080\r\n",(uint8_t*)"OK",500,2,0)) return 2;
	HAL_Delay(400);
			if(send_cmd_check(serial,(uint8_t *)"AT+CIPEVENT=OFF\r\n",(uint8_t*)"OK",200,5,0))return 6;
		if(send_cmd_check(serial,(uint8_t *)"AT+CIPRECVCFG=1\r\n",(uint8_t*)"OK",400,5,0))return 7;
	if(send_cmd_check(serial,(uint8_t *)"AT+CIPSENDRAW\r\n",(uint8_t*)"OK",200,5,0))return 8;	
	return 0;	
}

int wifi_set_mode_station(drv_serial_typedef *serial,char *ssid,char *password,char *ip,int port)
{
	uint8_t wifi_buff[70];
	memset(wifi_buff,0,70);
	if(send_cmd_check(serial,(uint8_t *)"AT+WSAPQ\r\n",(uint8_t*)"",200,5,1)){}
	if(send_cmd_check(serial,(uint8_t *)"AT+WJAPQ\r\n",(uint8_t*)"OK",200,5,1)){}
	HAL_Delay(1000);
	sprintf((char *)wifi_buff,"AT+WJAP=%s,%s\r\n",ssid,password);
	if(send_cmd_check(serial,wifi_buff,(uint8_t*)"OK",2000,5,1))return 1;
	if(send_cmd_check(serial,(uint8_t *)"AT+CIPSTOP=1\r\n",(uint8_t*)"OK",200,5,1))return 4;
	memset(wifi_buff,0,70);
	if(ip ==NULL) return 0;
	sprintf((char *)wifi_buff,"AT+CIPSTART=1,tcp_client,%s,%d\r\n",ip,port);
	if(send_cmd_check(serial,wifi_buff,(uint8_t*)"OK",800,5,1))return 5;
	if(send_cmd_check(serial,(uint8_t *)"AT+CIPEVENT=OFF\r\n",(uint8_t*)"OK",200,5,1))return 6;
	if(send_cmd_check(serial,(uint8_t *)"AT+CIPRECVCFG=1\r\n",(uint8_t*)"OK",400,5,1))return 7;
	if(send_cmd_check(serial,(uint8_t *)"AT+CIPSENDRAW\r\n",(uint8_t*)"OK",200,5,1))return 8;

	return 0;
}

void wifi_device_access_aliyun(drv_serial_typedef *serial,char *ProductKey,char *DeviceName,char *DeviceSecret)
{
    while(wifi_init(serial))
    {
        printf("Wi-Fi Check Error\r\n");
        delay_ms(1000);
    }	

    while(wifi_link_router(serial,WIFI_ACCOUNT,WIFI_PASSWORD))
    {
        printf("Error:Link the router failed,try link again\r\n");
        delay_ms(1000);
    }

    while(wifi_link_aliyun(serial,ALIYUN_SERVER_IP,ALIYUN_SERVER_PORT, DeviceName,  ProductKey, DeviceSecret))
    {
        printf("Error:Link the onenet failed,try link again\r\n");
        delay_ms(1000);		
    }

    while(comm_wifi_aliyun_subscribe_topic(serial,ProductKey,DeviceName)){
        printf("Error:subscribe topic failed,try link again\r\n");
        delay_ms(1000);		
    }
}
