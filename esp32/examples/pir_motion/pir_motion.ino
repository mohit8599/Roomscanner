/* RoomScanner PIR adapter example
 * Hardware: ESP32 + HC-SR501 PIR (OUT -> GPIO 27, VCC -> 5V/VIN as module specifies, GND -> GND)
 * Change Wi-Fi credentials and server IP. Keep credentials out of GitHub.
 */
#include <WiFi.h>
#include <HTTPClient.h>
const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* SERVER_URL = "http://192.168.1.7:5000/api/sensor";
const int PIR_PIN = 27;
int previousState = -1;
unsigned long lastPost = 0;
void postEvent(bool active) {
  if (WiFi.status() != WL_CONNECTED) return;
  HTTPClient http; http.setTimeout(4000); http.begin(SERVER_URL);
  http.addHeader("Content-Type", "application/json");
  String body = String("{\"device\":\"esp32-pir\",\"sensor\":\"pir\",\"event\":\"movement\",\"active\":") + (active ? "true" : "false") + ",\"metadata\":{\"gpio\":27}}";
  int code = http.POST(body); Serial.printf("Sensor POST: %d\n", code);
  if (code > 0) Serial.println(http.getString()); http.end();
}
void setup() {
  Serial.begin(115200); pinMode(PIR_PIN, INPUT);
  WiFi.mode(WIFI_STA); WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting"); unsigned long start=millis();
  while (WiFi.status()!=WL_CONNECTED && millis()-start<20000) { delay(500); Serial.print('.'); }
  Serial.println(WiFi.status()==WL_CONNECTED ? "\nWi-Fi connected" : "\nWi-Fi not connected; restart after fixing credentials");
  // PIR modules often need 30-60 seconds to stabilize after power-on.
}
void loop() {
  int state = digitalRead(PIR_PIN);
  if (state != previousState && millis()-lastPost > 1000) { postEvent(state == HIGH); previousState=state; lastPost=millis(); }
  delay(100);
}
