/*
 RoomScanner ESP32 Wi-Fi RSSI scanner.
 Change credentials and SERVER_URL before upload.
 Keep real credentials out of GitHub. Use only authorized test environments.
*/
#include <WiFi.h>
#include <HTTPClient.h>

const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
// Use desktop IPv4 from `ipconfig`, e.g. http://192.168.1.4:5000/api/scan
const char* SERVER_URL = "http://192.168.1.4:5000/api/scan";
const unsigned long INTERVAL_MS = 10000;
unsigned long lastScan = 0;

String escapeJson(const String& s) {
  String o;
  for (size_t i=0; i<s.length(); i++) {
    char c=s[i];
    if (c=='"' || c=='\\') { o+='\\'; o+=c; }
    else if (c=='\n') o+="\\n";
    else if (c=='\r') o+="\\r";
    else if ((uint8_t)c>=0x20) o+=c;
  }
  return o;
}
bool connectWiFi() {
  if (WiFi.status()==WL_CONNECTED) return true;
  WiFi.mode(WIFI_STA); WiFi.begin(WIFI_SSID,WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  unsigned long start=millis();
  while(WiFi.status()!=WL_CONNECTED && millis()-start<20000){delay(500);Serial.print(".");}
  Serial.println();
  if(WiFi.status()==WL_CONNECTED){Serial.print("ESP32 IP: ");Serial.println(WiFi.localIP());return true;}
  Serial.println("Wi-Fi failed; will retry."); return false;
}
void scanAndPost() {
  if(!connectWiFi()) return;
  Serial.println("Scanning nearby Wi-Fi networks...");
  int n=WiFi.scanNetworks(false,true);
  if(n<0){Serial.println("Scan failed.");return;}
  String payload="{\"device\":\"esp32\",\"networks\":[";
  int included=0;
  for(int i=0;i<n && included<30;i++){
    if(included) payload+=",";
    payload+="{\"ssid\":\""+escapeJson(WiFi.SSID(i))+"\",\"rssi\":"+String(WiFi.RSSI(i));
    payload+=",\"channel\":"+String(WiFi.channel(i))+"}";
    included++;
    Serial.printf("Network %d: %d dBm, channel %d\n",i+1,WiFi.RSSI(i),WiFi.channel(i));
  }
  payload+="]}"; WiFi.scanDelete();
  HTTPClient http; http.setTimeout(5000); http.begin(SERVER_URL);
  http.addHeader("Content-Type","application/json");
  int code=http.POST(payload); Serial.printf("HTTP response: %d\n",code);
  if(code>0) Serial.println(http.getString());
  else Serial.println("POST failed: check desktop IP, server and firewall.");
  http.end();
}
void setup(){Serial.begin(115200);delay(1000);Serial.println("\nRoomScanner ESP32 starting");connectWiFi();scanAndPost();lastScan=millis();}
void loop(){if(millis()-lastScan>=INTERVAL_MS){lastScan=millis();scanAndPost();}delay(50);}
