https://github.com/home-assistant/core/blob/dev/homeassistant/components/meteo_france/const.py#L42
https://yablyk.com/fr/precipitations-en-millimetres-comment-savoir-sil-va-pleuvoir-abondamment-ou-non/

## Build (PlatformIO)

This is a PlatformIO project targeting an ESP32 (Waveshare ESP32 Driver Board + GDEH075Z90 e-paper display).

1. Create `include/secrets.h` (gitignored) with:
   ```cpp
   #define SECRET_WIFI_SSID "..."
   #define SECRET_WIFI_PASSWORD "..."
   #define SECRET_HOME_ASSISTANT_HOST "..."
   #define SECRET_HOME_ASSISTANT_TOKEN "..."
   ```
2. Build: `pio run`
3. Upload: `pio run -t upload`
4. Serial monitor: `pio device monitor`