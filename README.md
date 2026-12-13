# LD2410 / LD2410B / LD2410C integration notes

These mmWave modules can report presence/moving/stationary targets depending on model and firmware. They are **not interchangeable with a generic UART parser**: packet framing and library APIs vary by module/firmware.

1. Confirm the exact model and firmware first.
2. Wire module TX -> ESP32 RX, module RX -> ESP32 TX if configuration is needed, and common GND. Power the module using its datasheet; do not assume ESP32 3.3V pin can power it.
3. Use the manufacturer's protocol documentation or a maintained library for your exact model to parse presence/moving/stationary state.
4. When parsed, POST a JSON event to `http://<COMPUTER_LAN_IP>:5000/api/sensor`, e.g.

```json
{
  "device": "esp32-ld2410",
  "sensor": "ld2410",
  "event": "presence",
  "active": true,
  "confidence": 0.8,
  "metadata": {"state": "moving"}
}
```

Do not upload credentials. This folder intentionally does not claim a one-size-fits-all LD2410 firmware sketch; verify the library/API against the exact module before flashing.
