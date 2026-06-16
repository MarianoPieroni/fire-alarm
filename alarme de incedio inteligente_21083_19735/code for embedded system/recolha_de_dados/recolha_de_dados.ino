#include <Wire.h>
#include "Adafruit_HTU21DF.h"

const int pinoMQ5 = 36; 

Adafruit_HTU21DF htu = Adafruit_HTU21DF();

void setup() {
  Serial.begin(115200);
  
  // Cabeçalho para o CSV
  Serial.println("timestamp,gas,temperature,humidity,label");

  if (!htu.begin()) {
    Serial.println("ERRO: Sensor HTU21D não encontrado!");
    while (1);
  }
}

void loop() {
  // 1. Ler os sensores
  int leituraBrutaGas = analogRead(pinoMQ5);
  float temperatura = htu.readTemperature();
  float humidade = htu.readHumidity();
  
  // 2. Obter o tempo atual em milissegundos
  unsigned long tempoAtual = millis();

  // 3. Enviar no formato CSV (Timestamp primeiro como definido no setup)
  Serial.print(tempoAtual);      // 1ª coluna: timestamp
  Serial.print(",");
  Serial.print(leituraBrutaGas); // 2ª coluna: gas
  Serial.print(",");
  Serial.print(temperatura);     // 3ª coluna: temperature
  Serial.print(",");
  Serial.print(humidade);        // 4ª coluna: humidity
  Serial.print(",");
  Serial.println("cozinhar");      // 5ª coluna: label

  delay(1000);
}