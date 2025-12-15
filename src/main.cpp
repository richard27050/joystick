

#include <Arduino.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <WiFiClientSecure.h>
#include "internet.h"
#include "certificados.h"
#include <Bounce2.h>

// ====================== DEFINIÇÕES ======================
#define BotaoA 15   // Frente
#define BotaoB 16   // Direita
#define BotaoC 17   // Trás
#define BotaoD 18   // Esquerda
#define BotaoE 8    // seguidor

#define AnX 4
#define AnY 5   // <<< ADICIONADO PARA O ANALÓGICO Y

Bounce botaoA, botaoB, botaoC, botaoD, botaoE;
JsonDocument doc;

// ====================== CONFIG MQTT ======================
const int mqtt_port = 8883;
const char *mqtt_id = "JoystickESP32";
const char *mqtt_PUB = "projeto/carrinho";

WiFiClientSecure espClient;
PubSubClient mqtt(espClient);

// ====================== PROTÓTIPOS ======================
void conectaMQTT();
void Callback(char *topic, byte *payload, unsigned int length);

int valorAnteriorAnX = 0;
int valorAnteriorAnY = 0;

// ====================== SETUP ======================
void setup()
{
  Serial.begin(9600);
  conectaWiFi();

  espClient.setCACert(AWS_ROOT_CA);
  espClient.setCertificate(AWS_CERT);
  espClient.setPrivateKey(AWS_KEY);

  mqtt.setServer(AWS_BROKER, mqtt_port);
  mqtt.setCallback(Callback);

  conectaMQTT();

  botaoA.attach(BotaoA, INPUT_PULLUP);
  botaoB.attach(BotaoB, INPUT_PULLUP);
  botaoC.attach(BotaoC, INPUT_PULLUP);
  botaoD.attach(BotaoD, INPUT_PULLUP);
  botaoE.attach(BotaoE, INPUT_PULLUP);

  botaoA.interval(5);
  botaoB.interval(5);
  botaoC.interval(5);
  botaoD.interval(5);
  botaoE.interval(5);

  pinMode(AnX, INPUT);
  pinMode(AnY, INPUT);   // <<< ADICIONADO

  Serial.println("Joystick MQTT pronto!");
}

// ====================== LOOP ======================
void loop()
{
  checkWiFi();
  if (!mqtt.connected())
    conectaMQTT();
  mqtt.loop();

  botaoA.update();
  botaoB.update();
  botaoC.update();
  botaoD.update();
  botaoE.update();

  // ======== LEITURA ANALÓGICOS ========
  int leituraX = analogRead(AnX);
  int mappedX = map(leituraX, 0, 4095, -100, 100);

  int leituraY = analogRead(AnY);
  int mappedY = map(leituraY, 0, 4095, -100, 100);

  // Detecta mudanças
  bool mudouAnalogico =
      abs(mappedX - valorAnteriorAnX) > 8 ||
      abs(mappedY - valorAnteriorAnY) > 8;

  if (botaoA.changed() || botaoB.changed() || botaoC.changed() ||
      botaoD.changed() || botaoE.changed() || mudouAnalogico)
  {
    valorAnteriorAnX = mappedX;
    valorAnteriorAnY = mappedY;

    bool a = !botaoA.read();
    bool b = !botaoB.read();
    bool c = !botaoC.read();
    bool d = !botaoD.read();
    bool e = !botaoE.read();

    doc.clear();
    doc["Botao0"] = a;
    doc["Botao1"] = b;
    doc["Botao2"] = c;
    doc["Botao3"] = d;
    doc["Botao4"] = e;

    doc["AnX"] = mappedX;
    doc["AnY"] = mappedY;   // <<< ADICIONADO

    String payload;
    serializeJson(doc, payload);

    Serial.print("Enviando: ");
    Serial.println(payload);
    mqtt.publish(mqtt_PUB, payload.c_str());
  }
}

// ====================== CALLBACK ======================
void Callback(char *topic, byte *payload, unsigned int length)
{
  String msg((char *)payload, length);
  Serial.printf("Mensagem recebida (tópico [%s]): %s\n", topic, msg.c_str());
}

// ====================== CONECTA MQTT ======================
void conectaMQTT()
{
  while (!mqtt.connected())
  {
    Serial.print("Conectando ao AWS IoT Core ...");
    if (mqtt.connect(mqtt_id))
    {
      Serial.println("Conectado!");
    }
    else
    {
      Serial.printf("Falhou (%d). Tentando novamente em 5s\n", mqtt.state());
      delay(5000);
    }
  }
}
