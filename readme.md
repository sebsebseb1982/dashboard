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
## Endpoint REST

Le dashboard ne passe plus en deep sleep : il reste allumé, se rafraîchit toutes
les `REFRESH_RATE_IN_MINUTES` minutes et expose un petit serveur HTTP sur le port 80.

| Méthode | Route      | Effet                                                        |
|---------|------------|--------------------------------------------------------------|
| `*`     | `/refresh` | Planifie un rafraîchissement de l'écran (réponse `202` immédiate) |
| `GET`   | `/`        | Renvoie l'IP et l'uptime                                     |

```
curl http://<ip-du-dashboard>/refresh
```

L'adresse IP est affichée sur le port série au démarrage.

## Météo du comportement

Une ligne par enfant (Léa, Alice), alimentée par Home Assistant :
`counter.smileys_<prenom>` et `counter.surprises_<prenom>`.
Le compteur de smileys est affiché modulo 5 (progression vers la prochaine surprise).
