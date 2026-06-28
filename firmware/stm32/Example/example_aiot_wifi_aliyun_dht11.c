#include "main.h"
#include "delay/delay.h"
#include "dht11/dht11.h"
#include "emw3080/comm_emw3080.h"
#include "stdio.h"

#define ProductKey      "1CdH5mH3hN"
#define DeviceName      "locker001"
#define DeviceSecret    "version=2018-10-31&res=product%2F1CdH5mH3hN%2Fdevices%2Flocker001&et=2687424000&method=md5&sign=zE0x6aMjlVufpMCzzOXnJw%3D%3D"

static uint8_t temperature=25, humidity=60;

static int property_post_create_packet(char *buf)
{
    if(buf==NULL) return 0;
    int p=0;
    p += sprintf(buf+p, "{\"id\":\"12\",\"version\":\"1.0\",\"params\":{");
    p += sprintf(buf+p, "\"temp_value\":{\"value\":%d},", temperature);
    p += sprintf(buf+p, "\"humidity_value\":{\"value\":%d}}}", humidity);
    return p;
}

void example_aiot_wifi_aliyun_dht11()
{
    int postDataRetResult = 0,post_data_len;
    drv_serial_init(&serial_wireless,&huart3,&htim6);
    drv_serial_start(&serial_wireless);
    printf("Smart Locker OneNET\r\n");
    delay_init(80);

    static uint8_t tim_cnt=5;
    char post_data[80];

    wifi_device_access_aliyun(&serial_wireless,ProductKey,DeviceName,DeviceSecret);
    printf("Link OneNET OK\r\n");
    comm_wifi_aliyun_property_topic_only_set(&serial_wireless,ProductKey,DeviceName);

    while(1)
    {
        printf("T=%d H=%d\r\n", temperature, humidity);
        if(++tim_cnt>=5)
        {
            memset(post_data,0,sizeof(post_data));
            post_data_len = property_post_create_packet(post_data);
            postDataRetResult = comm_wifi_aliyun_property_topic_only_send(
                &serial_wireless,ProductKey,DeviceName,post_data,post_data_len);
            if(postDataRetResult == 2)
            {
                wifi_device_access_aliyun(&serial_wireless,ProductKey,DeviceName,DeviceSecret);
                comm_wifi_aliyun_property_topic_only_set(&serial_wireless,ProductKey,DeviceName);
            }
            tim_cnt=0;
        }
        delay_ms(1000);
    }
}
