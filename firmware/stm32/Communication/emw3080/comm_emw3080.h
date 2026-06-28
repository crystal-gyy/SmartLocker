#ifndef __COMM_EMW3080_H__
#define __COMM_EMW3080_H__

#include "comm_port.h"

#include "string.h"

#define ALIYUN_SERVER_IP 		"mqtts.heclouds.com"
#define ALIYUN_SERVER_PORT 	1883


#define WIFI_ACCOUNT  "gyy"
#define WIFI_PASSWORD "1234567890"           

       



#define AP_ACCOUNT  	"Terabits"     
#define AP_PASSWORD 	"12345678"      

#define NODE1_SERVER_IP "10.10.10.1"
#define NODE1_SERVER_PORT 8080

int wifi_init(drv_serial_typedef *serial);
int wifi_link_router(drv_serial_typedef *serial,char *account,char *password);
int wifi_link_aliyun(drv_serial_typedef *serial,char *ip,int port,char *clientid,char *username,char *password);
int comm_wifi_aliyun_subscribe_topic(drv_serial_typedef *serial,char *productkey,char *devicename);
int comm_wifi_aliyun_property_topic_post(drv_serial_typedef *serial,char *productkey,char *devicename,char *post,int len);

void wifi_device_access_aliyun(drv_serial_typedef *serial,char *ProductKey,char *DeviceName,char *DeviceSecret);
int comm_wifi_aliyun_property_topic_only_set(drv_serial_typedef *serial,char *productkey,char *devicename);
int comm_wifi_aliyun_property_topic_only_send(drv_serial_typedef *serial,char *productkey,char *devicename,char *post,int len);

int wifi_set_mode_ap(drv_serial_typedef *serial,char *ssid,char *pwd);
int wifi_set_mode_station(drv_serial_typedef *serial,char *ssid,char *password,char *ip,int port);
char *aliyun_clientid_trans(char *clientid,char *clientid_emw3080);
#endif
