/* RoomScanner HC-SR04 distance adapter example
 * TRIG -> GPIO 5, ECHO -> GPIO 18 through a voltage divider/level shifter (ESP32 GPIO is 3.3V tolerant only).
 * Use only for a simple bench test; distance is not automatically a person identity/3D position.
 */
#include <WiFi.h>
#include <HTTPClient.h>
const char* WIFI_SSID="YOUR_WIFI_NAME";
const char* WIFI_PASSWORD="YOUR_WIFI_PASSWORD";
const char* SERVER_URL="http://192.168.1.7:5000/api/sensor";
const int TRIG_PIN=5, ECHO_PIN=18;
unsigned long lastPost=0;
float readCm(){ digitalWrite(TRIG_PIN,LOW); delayMicroseconds(3); digitalWrite(TRIG_PIN,HIGH); delayMicroseconds(10); digitalWrite(TRIG_PIN,LOW); unsigned long us=pulseIn(ECHO_PIN,HIGH,30000); if(!us)return -1; return us*0.0343f/2.0f; }
void setup(){Serial.begin(115200);pinMode(TRIG_PIN,OUTPUT);pinMode(ECHO_PIN,INPUT);WiFi.mode(WIFI_STA);WiFi.begin(WIFI_SSID,WIFI_PASSWORD);Serial.print("Connecting");unsigned long s=millis();while(WiFi.status()!=WL_CONNECTED&&millis()-s<20000){delay(500);Serial.print('.');}Serial.println(WiFi.status()==WL_CONNECTED?"\nWi-Fi connected":"\nWi-Fi failed");}
void loop(){float cm=readCm();if(cm>0){Serial.printf("Distance: %.1f cm\n",cm);if(millis()-lastPost>1000&&WiFi.status()==WL_CONNECTED){HTTPClient http;http.setTimeout(4000);http.begin(SERVER_URL);http.addHeader("Content-Type","application/json");String body=String("{\"device\":\"esp32-hcsr04\",\"sensor\":\"hc-sr04\",\"event\":\"distance_sample\",\"active\":")+(cm<150?"true":"false")+",\"distance_cm\":"+String(cm,1)+",\"metadata\":{\"threshold_cm\":150}}";int code=http.POST(body);Serial.printf("POST: %d\n",code);http.end();lastPost=millis();}}delay(200);}
