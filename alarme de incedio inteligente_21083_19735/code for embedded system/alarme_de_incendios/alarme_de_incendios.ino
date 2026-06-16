#include <Wire.h>
#include <Adafruit_HTU21DF.h>
#include <Alarme_Inteligente_ESP32_inferencing.h>

Adafruit_HTU21DF htu = Adafruit_HTU21DF();

// --- CONFIGURAÇÃO DOS PINOS ---
#define MQ5_PIN     36   // SENSOR DE GAS no GPIO 36
#define LED_AMARELO 25   // LED AMARELO no GPIO 25
#define LED_VERMELHO 14  // LED Vermelho no GPIO 14
#define BUZZER      27   // Buzzer no GPIO 27

#define NUM_FEATURES EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE 

//por causa de divergencia de temperatura
float temp_base = 0.0;
float hum_base = 0.0;
float gas_base = 0.0;

void setup() {
    Serial.begin(115200);
    while (!Serial); 

    Serial.println("A inicializar os sensores (MQ-5 e HTU21DF)...");
    if (!htu.begin()) {
        Serial.println("Sensor HTU21DF não foi encontrado! Verifica as ligações I2C (SDA/SCL).");
        while (1); 
    }
    
    pinMode(MQ5_PIN, INPUT);
    pinMode(LED_AMARELO, OUTPUT);
    pinMode(LED_VERMELHO, OUTPUT);
    pinMode(BUZZER, OUTPUT);    
    
    // Teste rápido ao iniciar (Liga tudo 1 segundo e desliga)
    digitalWrite(LED_AMARELO, HIGH);
    digitalWrite(LED_VERMELHO, HIGH);
    tone(BUZZER, 3000);
    delay(1000);
    digitalWrite(LED_AMARELO, LOW);
    digitalWrite(LED_VERMELHO, LOW);
    noTone(BUZZER);  
    Serial.println("[SETUP] Concluído com sucesso. Sistema Pronto!");

    //por causa de divergencia de temperatura
    delay(1000); 
    temp_base = htu.readTemperature();
    hum_base = htu.readHumidity();
    gas_base = analogRead(MQ5_PIN);
}

void loop() {

    // 1. LEITURA REAL DOS SENSORES
    float temp_atual = htu.readTemperature();
    float hum_atual = htu.readHumidity();
    float gas_atual = analogRead(MQ5_PIN);

    // Aplica a compensação para entregar à IA exatamente os valores médios de casa (Ex: 20°C e 60%)
    float temp = temp_atual - temp_base + 20.0; 
    float hum = hum_atual - hum_base + 70.0; // Substitui pelo valor médio de humidade
    float gas = gas_atual - gas_base + 1000.0;
    float features[NUM_FEATURES];
    
    // 2. MAPEAR AS 12 FEATURES COM PREENCHIMENTO SEGURO
    for (int i = 0; i < NUM_FEATURES; i++) {
        features[i] = 0.0;
    }

    if (NUM_FEATURES == 12) {
        //media 
        features[0] = gas; features[1] = temp;  features[2] = hum;
        //desvio padrao
        features[3] = gas;  features[4] = temp;  features[5] = hum;
        //Assimetria
        features[6] = gas;  features[7] = temp;  features[8] = hum;
        //achatamento
        features[9] = gas;  features[10] = temp; features[11] = hum;
    }

    // 3. Execução do classificador TinyML
    signal_t signal;
    numpy::signal_from_buffer(features, NUM_FEATURES, &signal);
    ei_impulse_result_t result = { 0 };
    EI_IMPULSE_ERROR res = run_classifier(&signal, &result, false);
    if (res != EI_IMPULSE_OK) return;

    // 4. Análise de Resultados
    Serial.printf("\n[Sensores] T: %.1f°C | H: %.1f%% | Gás Leitura: %.0f\n", temp, hum, gas);
    
    int melhor_classe_idx = 0;
    float maior_probabilidade = 0.0;
    for (size_t ix = 0; ix < EI_CLASSIFIER_LABEL_COUNT; ix++) {
       if (result.classification[ix].value > maior_probabilidade) {
            maior_probabilidade = result.classification[ix].value;
            melhor_classe_idx = ix;
        }
    }
    String estado = String(result.classification[melhor_classe_idx].label);
    
    // 5. ATUADORES (Ações baseadas na IA)
    if (maior_probabilidade > 0.80) {
       Serial.printf("Estado Detetado: %s (Certeza: %.2f%%)\n", estado.c_str(), maior_probabilidade * 100);
       
       if (estado == " EMERGENCY_FIRE") {
          Serial.println("INCÊNDIO DETETADO!");
          digitalWrite(LED_AMARELO, LOW);
          
          digitalWrite(LED_VERMELHO,HIGH);
          tone(BUZZER,3500);

          // Sirene de Incêndio rápida e agressiva
          /*
          for (int i = 0; i < 4; i++) {
              digitalWrite(LED_VERMELHO, HIGH);
              tone(BUZZER, 3500); // Tom bem agudo
              delay(100);
              digitalWrite(LED_VERMELHO, LOW);
              noTone(BUZZER);
              delay(100);
          }
         */
       } 
       else if (estado == "GAS_LEAK") {
           Serial.println("FUGA DE GÁS DETETADA!");
           digitalWrite(LED_VERMELHO, LOW);
           digitalWrite(LED_AMARELO, HIGH); // LED Amarelo fixo indica aviso de gás
           
           // Tom intermédio (2000Hz) a apitar de forma pausada
           tone(BUZZER, 2000); 
           delay(300);
           noTone(BUZZER);
       } 
       else if (estado == "COOKING") {
           Serial.println("Cozinha ativa. Operação normal.");
           digitalWrite(LED_AMARELO, LOW);
           digitalWrite(LED_VERMELHO, LOW);
           noTone(BUZZER);
       } 
       else if (estado == "NORMAL") {
           Serial.println("Tudo seguro.");
           digitalWrite(LED_AMARELO, LOW);
           digitalWrite(LED_VERMELHO, LOW);
           noTone(BUZZER);
       }
    } else {
        Serial.println("Estado incerto.");
        noTone(BUZZER);
        // Pisca ambos os LEDs como aviso de incerteza da IA
        digitalWrite(LED_AMARELO, HIGH);
        digitalWrite(LED_VERMELHO, HIGH);
        delay(200);
        digitalWrite(LED_AMARELO, LOW);
        digitalWrite(LED_VERMELHO, LOW);
    }
    
    delay(1000); // Janela de atualização entre inferências
}