#pragma once
#define PIN_DS18B20   15   
#define PIN_DHT22      4   
#define PIN_DOOR      14   
#define PIN_LDR       34   
#define PIN_LED_OK    32  
#define PIN_LED_COOL  26   
#define PIN_LED_ALARM 27  
#define PIN_BUZZER    25   

#define RFID_SS        5
#define RFID_RST      16

#define LCD_ADDR    0x27

#define CH_BUZZER  0


#define DEFAULT_COOL_ON      6.0f   
#define DEFAULT_COOL_OFF     4.0f   
#define DEFAULT_TEMP_CRIT    8.0f   
#define TEMP_CRIT_HYST       1.0f   
#define DEFAULT_DOOR_MAX_S   30   
#define LIGHT_ON_THRESHOLD   2000   
#define SENSOR_GRACE_MS      3000   


#define RFID_POLL_MS        200    
#define ACCESS_MAX_FAILS      3     
#define ACCESS_LOCK_MS    10000
#define ACCESS_MSG_MS      2500


#define PERIOD_TEMP_MS     1000
#define PERIOD_DHT_MS      2000
#define PERIOD_DISPLAY_MS   500
#define DEBOUNCE_MS          50


#define BLINK_TEMP_US    200000  
#define BLINK_DOOR_US    500000   
#define BLINK_SENSOR_US 1000000   


#define LOG_SIZE 8   


#define NET_ENABLED       1                      
#define WIFI_SSID         "Wokwi-GUEST"          
#define WIFI_PASS         ""
#define WIFI_CHANNEL      6
#define MQTT_BROKER       "broker.hivemq.com"    
#define MQTT_PORT         1883

#define MQTT_TOPIC_BASE   "enetcom/2gii/sccs/rekik"
#define NET_PUBLISH_MS    5000                  
#define THINGSPEAK_KEY    ""                     
#define THINGSPEAK_MS     20000                  
