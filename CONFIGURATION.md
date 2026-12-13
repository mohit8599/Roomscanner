# Configuration quick reference

## Network scanner
Edit `esp32/roomscanner_esp32.ino`:
- `WIFI_SSID`: Wi-Fi network name.
- `WIFI_PASSWORD`: password for that network.
- `SERVER_URL`: `http://<computer-LAN-IP>:5000/api/scan`.
- `INTERVAL_MS`: scan interval in milliseconds (default 10000).

## PIR example
Edit `esp32/examples/pir_motion/pir_motion.ino`:
- Set credentials and `SERVER_URL` to `/api/sensor`.
- `PIR_PIN` defaults to GPIO 27; update to match your wiring.

## HC-SR04 example
Edit `esp32/examples/ultrasonic_distance/ultrasonic_distance.ino`:
- Set credentials and `SERVER_URL` to `/api/sensor`.
- `TRIG_PIN` defaults to GPIO 5; `ECHO_PIN` defaults to GPIO 18.
- Protect ESP32 input pins from 5V echo signals with a divider/level shifter.

Do not put credentials in GitHub. Keep the computer's firewall restricted to your private LAN.
