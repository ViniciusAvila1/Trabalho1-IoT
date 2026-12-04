# Irrigação Inteligente de Horta – IoT

Projeto da disciplina **IoT – Internet das Coisas** (Desenvolvimento de Software Multiplataforma, Fatec Franca), com o prof. Marcio Maestrelo Funes.  
Aluno: **Vinicius Vicente Avila Lima**.

Sistema de monitoramento e irrigação automática de uma horta, prototipado no **Wokwi** com **ESP32**. Os dados são enviados ao **Blynk IoT** por **MQTT**, onde também é possível ajustar o limite de irrigação e controlar manualmente a luz de cultivo.

📄 Relatório técnico: [Relatorio_Irrigacao_Inteligente.pdf](Relatorio_Irrigacao_Inteligente.pdf)

## Como funciona

| Tipo | Componente | Função |
|---|---|---|
| Sensor simulado | Potenciômetro (GPIO34) | Simula a umidade do solo, de 0 a 100% |
| Sensor | LDR (GPIO35) | Mede a luminosidade, de 0 a 100% |
| Atuador automático | Relé (GPIO25) | Representa a bomba; liga quando o solo está abaixo do limite e o sol não está forte. Desliga ao atingir limite + 30 pontos percentuais |
| Alerta automático | LED vermelho (GPIO21) | Acende quando a umidade do solo fica abaixo de 15% |
| Atuador manual | LED roxo (GPIO19) | Luz de cultivo, controlada pelo botão no Blynk |

Por padrão, a irrigação começa abaixo de **30%** de umidade. Com luminosidade a partir de **70%**, a rega é adiada, exceto quando o solo está crítico (abaixo de 15%). O limite pode ser ajustado pelo slider do dashboard.

## Tópicos MQTT

O ESP32 usa a biblioteca **PubSubClient** e se conecta ao broker do Blynk (`blynk.cloud:1883`, usuário `device`, senha = Auth Token).

| Tópico | Sentido | Finalidade |
|---|---|---|
| `ds/UmidadeSolo` | ESP32 → Blynk | Umidade do solo (%) |
| `ds/Luminosidade` | ESP32 → Blynk | Luminosidade (%) |
| `ds/Bomba` | ESP32 → Blynk | Estado da bomba |
| `ds/SoloCritico` | ESP32 → Blynk | Estado do alerta de solo crítico |
| `downlink/ds/LuzCultivo` | Blynk → ESP32 | Controle manual da luz de cultivo |
| `downlink/ds/LimiteIrrigacao` | Blynk → ESP32 | Ajuste do limite de irrigação |
| `get/ds` | ESP32 → Blynk | Solicita os últimos valores ao conectar |

## Arquivos

- `sketch.ino`: firmware do ESP32, regra de irrigação e comunicação MQTT
- `diagram.json`: circuito do Wokwi
- `libraries.txt`: biblioteca PubSubClient
- `Relatorio_Irrigacao_Inteligente.pdf`: relatório técnico

## Rodando

1. Crie um projeto ESP32 no [Wokwi](https://wokwi.com) e use o conteúdo de `sketch.ino`, `diagram.json` e `libraries.txt`.
2. No Blynk, crie um template e os datastreams: UmidadeSolo (V0), Luminosidade (V1), Bomba (V2), LuzCultivo (V3), SoloCritico (V4) e LimiteIrrigacao (V5). Crie um dispositivo a partir do template.
3. Copie o Auth Token do dispositivo para `BLYNK_AUTH_TOKEN` em `sketch.ino`. Mantenha o token privado.
4. O firmware usa a rede `Wokwi-GUEST`, sem senha, e o broker `blynk.cloud` na porta `1883`.
5. Inicie a simulação e acompanhe as leituras pelo Monitor Serial e pelo dashboard Blynk.

