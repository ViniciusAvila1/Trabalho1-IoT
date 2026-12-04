// ============================================================
//  Irrigacao Inteligente de Horta - ESP32 + MQTT (Blynk.Cloud)
// ------------------------------------------------------------
//  Sensores : potenciometro (umidade do solo) e LDR (luminosidade)
//  Atuadores: rele da bomba d'agua  -> automatico (regra)
//             LED roxo luz de cultivo -> manual (botao Blynk)
//             LED vermelho solo critico -> automatico (alerta)
// ============================================================

#include <WiFi.h>
#include <PubSubClient.h>

#define BLYNK_TEMPLATE_ID   "TMPL2lEV5b0oa"
#define BLYNK_TEMPLATE_NAME "Irrigacao Inteligente"
#define BLYNK_AUTH_TOKEN    "COLE_AQUI_O_AUTH_TOKEN"

// ---------- rede e broker ----------
#define WIFI_SSID    "Wokwi-GUEST"
#define WIFI_SENHA   ""
#define BROKER       "blynk.cloud"
#define PORTA_MQTT   1883

// ---------- pinos ----------
#define PINO_SOLO     34   // potenciometro (ADC)
#define PINO_LDR      35   // saida analogica do LDR (ADC)
#define PINO_BOMBA    25   // rele da bomba
#define PINO_CULTIVO  19   // LED roxo
#define PINO_CRITICO  21   // LED vermelho

// ---------- parametros da regra ----------
#define SOLO_CRITICO   15    // abaixo disso irriga mesmo com sol forte
#define SOL_FORTE      70    // luminosidade (%) considerada sol forte
#define FAIXA_DESLIGA  30    // bomba desliga em limite + 30 %

WiFiClient   rede;
PubSubClient mqtt(rede);

struct Horta {
  int  umidadeSolo  = 0;     // %
  int  luminosidade = 0;     // %
  int  limite       = 30;    // % (ajustado pelo slider)
  bool bomba        = false;
  bool luzCultivo   = false;
  bool critico      = false;
} horta;

unsigned long ultimaLeitura = 0;

// ------------------------------------------------------------
void enviar(const char* nome, int valor) {
  char topico[40];
  snprintf(topico, sizeof(topico), "ds/%s", nome);
  mqtt.publish(topico, String(valor).c_str());
}

void comandoRecebido(char* topic, byte* dados, unsigned int tam) {
  String valor;
  for (unsigned int i = 0; i < tam; i++) valor += (char)dados[i];
  String topico(topic);
  Serial.println("[MQTT] " + topico + " = " + valor);

  if (topico.endsWith("/LuzCultivo")) {
    horta.luzCultivo = valor.toInt() == 1;
    digitalWrite(PINO_CULTIVO, horta.luzCultivo);
    Serial.println(horta.luzCultivo ? "  luz de cultivo LIGADA pelo app"
                                    : "  luz de cultivo DESLIGADA pelo app");
  }
  if (topico.endsWith("/LimiteIrrigacao")) {
    horta.limite = valor.toInt();
    Serial.printf("  novo limite de irrigacao: %d%%\n", horta.limite);
  }
}

void garantirConexao() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.print("WiFi");
    WiFi.begin(WIFI_SSID, WIFI_SENHA, 6);
    while (WiFi.status() != WL_CONNECTED) { delay(300); Serial.print("."); }
    Serial.println(" conectado");
  }
  while (!mqtt.connected()) {
    Serial.print("MQTT Blynk... ");
    String id = "horta-" + String((uint32_t)ESP.getEfuseMac(), HEX);
    if (mqtt.connect(id.c_str(), "device", BLYNK_AUTH_TOKEN)) {
      Serial.println("ok");
      mqtt.subscribe("downlink/#");
      mqtt.publish("get/ds", "LuzCultivo,LimiteIrrigacao");
    } else {
      Serial.printf("erro %d\n", mqtt.state());
      delay(3000);
    }
  }
}

// Regra de negocio: decide se a bomba deve ficar ligada
void decidirIrrigacao() {
  bool solForte  = horta.luminosidade >= SOL_FORTE;
  horta.critico  = horta.umidadeSolo < SOLO_CRITICO;
  bool antes     = horta.bomba;

  if (horta.umidadeSolo < horta.limite && (!solForte || horta.critico)) {
    horta.bomba = true;                                    // solo seco
  } else if (horta.umidadeSolo >= horta.limite + FAIXA_DESLIGA) {
    horta.bomba = false;                                   // solo ja molhado
  } else if (solForte && !horta.critico) {
    horta.bomba = false;                                   // espera o sol baixar
  }

  digitalWrite(PINO_BOMBA, horta.bomba);
  digitalWrite(PINO_CRITICO, horta.critico);

  if (horta.bomba != antes) {
    Serial.printf("  >> bomba %s (solo %d%%, luz %d%%, limite %d%%)\n",
                  horta.bomba ? "LIGADA" : "DESLIGADA",
                  horta.umidadeSolo, horta.luminosidade, horta.limite);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PINO_BOMBA, OUTPUT);
  pinMode(PINO_CULTIVO, OUTPUT);
  pinMode(PINO_CRITICO, OUTPUT);

  mqtt.setServer(BROKER, PORTA_MQTT);
  mqtt.setCallback(comandoRecebido);
  garantirConexao();
}

void loop() {
  garantirConexao();
  mqtt.loop();

  if (millis() - ultimaLeitura < 2000) return;
  ultimaLeitura = millis();

  horta.umidadeSolo  = map(analogRead(PINO_SOLO), 0, 4095, 0, 100);
  horta.luminosidade = map(analogRead(PINO_LDR), 4095, 0, 0, 100);  // mais luz = tensao menor

  decidirIrrigacao();

  enviar("UmidadeSolo",  horta.umidadeSolo);
  enviar("Luminosidade", horta.luminosidade);
  enviar("Bomba",        horta.bomba);
  enviar("SoloCritico",  horta.critico);

  Serial.printf("solo=%d%% luz=%d%% bomba=%s critico=%s cultivo=%s\n",
                horta.umidadeSolo, horta.luminosidade,
                horta.bomba ? "ON" : "off", horta.critico ? "SIM" : "nao",
                horta.luzCultivo ? "ON" : "off");
}
