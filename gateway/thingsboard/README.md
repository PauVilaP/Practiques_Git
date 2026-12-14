# P5 · Configuració del gateway i de ThingsBoard

El gateway és el Raspberry de la P4 (Mosquitto, Node-RED, InfluxDB, PostgreSQL i Grafana). A la P5 s'hi afegeixen tres pestanyes de Node-RED (`flows/p5.json`) i la configuració de ThingsBoard Cloud que hi ha en aquesta carpeta.

## Fitxers

| Fitxer | Què és |
|---|---|
| `tauler_telemetria.json` | Tauler `P5 · Telemetria`, la rèplica del tauler de Grafana de la P4 |
| `tauler_alarmes.json` | Tauler `P5 · Alarmes`: comptadors i historial d'alarmes |
| `tauler_control.json` | Tauler `P5 · Control`: estat de node01 i actuadors (RPC) |
| `regles_alarma_node_p5.json` | Regles d'alarma del perfil `Node P5` (temperatura, humitat i inactivitat) |
| `cadena_alarmes_telegram.json` | Cadena de regles `P5 · Alarmes a Telegram` |
| `perfil_node_p5.json` | Perfil de dispositiu `Node P5` |

Els taulers es poden importar a ThingsBoard des de *Dashboards → + → Import dashboard*.

## Pont entre el Mosquitto i ThingsBoard (`P5 · ThingsBoard`)

Node-RED es connecta a `mqtt.thingsboard.cloud:8883` (TLS) com el dispositiu `Gateway P5` i fa servir la Gateway API:

| Sentit | Tema de ThingsBoard | D'on surt / on va |
|---|---|---|
| → TB | `v1/gateway/connect` | Anuncia node01…node04 amb el perfil `Node P5` |
| → TB | `v1/gateway/telemetry` | Últim valor de `temp` i `hum` de cada aparell, cada 15 s (`uvic/se2627/pauvila/+/telemetria/+`) |
| → TB | `v1/gateway/attributes` | `ubicacio` (inventari de PostgreSQL) i, de node01, `connexio`, `transmissio`, `versio` i `periode` (temes retinguts `status/#` i `config/#`) |
| TB → | `v1/gateway/rpc` | Ordres dels actuadors: `getTransmissio`, `setTransmissio` → `cmd/transmissio`; `getPeriode`, `setPeriode` → `config/periode` (retingut); `ota` → `cmd/ota` |

Les ordres arriben a l'AtomS3 sempre pel Mosquitto, amb el mateix format que a la P3.

## Alarmes

| Alarma | Gravetat | Es crea quan | S'esborra quan |
|---|---|---|---|
| Temperatura alta | Major | `temp` > 26 | `temp` < 25 |
| Humitat alta | Major | `hum` > 80 | `hum` < 75 |
| Node inactiu | Critical | `active` = false | `active` = true |

A node01 hi ha l'atribut de servidor `inactivityTimeout` = 60000 (ms). La cadena principal envia `Alarm Created` i `Alarm Cleared` a `P5 · Alarmes a Telegram`, que crida l'API de Telegram (`sendMessage`).

## Secrets (no són al repositori)

- Token d'accés del dispositiu `Gateway P5`: és a les credencials del broker `ThingsBoard Cloud (Gateway P5)` de Node-RED.
- Token del bot de Telegram: a les credencials del node `telegram bot` de Node-RED i, a ThingsBoard, al *Secrets storage* amb el nom `telegramBotToken` (la cadena de regles només hi fa referència amb `${secret:telegramBotToken;type:TEXT}`).
- Usuari i contrasenya de PostgreSQL: a les credencials del node de configuració `Inventari (PostgreSQL)`.

## Servidor OTA (`P5 · Servidor OTA`)

- `GET /ota/<fitxer>.bin` serveix els firmwares de `/home/pau/ota` (400 si el nom no és vàlid, 404 si no hi és).
- `GET/POST /ota-puja`: formulari per pujar un `.bin`, que es desa com a `p5_node_<versió>.bin`.
