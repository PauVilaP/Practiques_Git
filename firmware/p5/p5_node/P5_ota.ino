// =====================================================================
// PESTANYA P5 - Actualitzacio del firmware per OTA (exercici 2 de la P5)
// NOU PRÀCTICA 5: tota aquesta pestanya es nova
// =====================================================================
// Com funciona:
//   1. Al Raspberry hi ha el firmware nou (.bin), que Node-RED serveix per HTTP a
//      http://<IP del Raspberry>:1880/ota/<fitxer>   (pestanya "P5 · Servidor OTA")
//   2. Algu (Telegram o ThingsBoard, a traves de Node-RED) publica a .../node01/cmd/ota:
//        {"id":"u123","versio":"1.1","fitxer":"p5_node_1.1.bin"}
//   3. Si la versio es diferent de la que porta, el node es descarrega el .bin i l'escriu
//      a l'altra particio d'aplicacio (la memoria en te dues: app0 i app1). Si la
//      descarrega falla, continua amb el programa d'ara.
//   4. Es reinicia amb el firmware nou, que publica la seva versio a .../status/versio.
// La IP del servidor es la del broker (el Raspberry): no s'ha d'escriure enlloc.
// L'estat de l'actualitzacio es publica a .../ack/ota, com els altres acusaments.
// Els temes T_OTA i T_VERSIO son a la llista de temes de P3_mqtt.ino.

#define Y_VERSIO 116    // linia de la versio (la del POST de la P2, que esta apagat), mida 1

// La versio a la pantalla
void p5DibuixaVersio() {
  if (avisReset) return;
  pantallaLinia(Y_VERSIO, "Firmware v" FW_VERSIO, TFT_WHITE, 1);
}

// En connectar-se al broker: es subscriu a les ordres d'OTA i diu quina versio porta
void p5Connectat() {
  mqtt.subscribe(T_OTA, 1);
  mqtt.publish(T_VERSIO, FW_VERSIO, true);   // retinguda: qui arribi despres la sabra
}

// Ha arribat una ordre a .../cmd/ota
void p5Ota(const char* id, JsonDocument& doc) {
  JsonDocument ack;
  ack["id"] = id;
  String versio = doc["versio"] | "";
  String fitxer = doc["fitxer"] | "";

  if (versio.length() == 0 || fitxer.length() == 0) {
    ack["ok"] = false;
    ack["error"] = "falten la versio o el fitxer";
    ack["valor"] = FW_VERSIO;
    enviaAck("ota", ack);
    return;
  }
  if (versio == FW_VERSIO) {
    ack["ok"] = false;
    ack["error"] = "ja porto aquesta versio";
    ack["valor"] = FW_VERSIO;
    enviaAck("ota", ack);
    return;
  }

  String url = "http://" + brokerIp + ":1880/ota/" + fitxer;
  Serial.printf("[OTA] De la v%s a la v%s: %s\n", FW_VERSIO, versio.c_str(), url.c_str());
  pantallaLinia(Y_VERSIO, "OTA: descarregant...", TFT_ORANGE, 1);
  ack["ok"] = true;
  ack["valor"] = "descarregant la v" + versio;
  enviaAck("ota", ack);

  // Descarrega i escriu el firmware nou. Mentrestant el loop() queda aturat uns segons
  WiFiClient clientOta;
  httpUpdate.rebootOnUpdate(false);       // reiniciem nosaltres, despres d'avisar
  t_httpUpdate_return r = httpUpdate.update(clientOta, url);

  JsonDocument fi;
  fi["id"] = id;
  if (r == HTTP_UPDATE_OK) {
    fi["ok"] = true;
    fi["valor"] = "v" + versio + " instal.lada, em reinicio";
    enviaAck("ota", fi);
    Serial.println("[OTA] Correcte. Reinicio");
    pantallaLinia(Y_VERSIO, "OTA ok: reiniciant", TFT_GREEN, 1);
    delay(500);
    mqtt.disconnect();
    ESP.restart();
  } else {
    fi["ok"] = false;
    fi["error"] = httpUpdate.getLastErrorString();
    fi["valor"] = FW_VERSIO;               // es queda amb la que tenia
    enviaAck("ota", fi);
    Serial.printf("[OTA] Error: %s\n", httpUpdate.getLastErrorString().c_str());
    p5DibuixaVersio();
  }
}
