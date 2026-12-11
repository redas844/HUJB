# 💧 Supervisório Hídrico IoT com JSN-SR04T e ESP32 — HUJB / SIF

Sistema de telemetria e monitoramento em tempo real do nível de reservatórios de água desenvolvido para o **Setor de Infraestrutura Física (SIF)** do **Hospital Universitário Júlio Bandeira (HUJB/EBSERH/UFCG)**.

O projeto substitui medições manuais e sistemas analógicos instáveis por uma arquitetura digital sem contato, eliminando riscos de trabalho em altura (**NR-35**) e garantindo rastreabilidade operacional em conformidade com o **Manual de Infraestrutura Física da Rede EBSERH**.

---

## 🏗️ Arquitetura do Sistema

O fluxo de dados opera em quatro camadas principais:

```text
[Sonda JSN-SR04T] ──► [ESP32 DevKit V1] ──► [Broker MQTT (TLS/SSL)] ──► [Painel Web SCADA]
 (Pulso Ultrassônico)   (Filtro Mediana)       (Porta 8883 / WSS)         (Litros + Log CSV)
```

1. **Sensoriamento (JSN-SR04T / AJ-SR04M):** Medição ultrassônica sem contato físico com a água.
2. **Processamento Embarcado (ESP32):** Coleta de 7 amostras por ciclo (a cada 5s), aplicação de **filtro de mediana** para descarte de ecos falsos e conversão em percentual de volume.
3. **Telemetria em Nuvem (MQTT):** Comunicação segura via TLS/SSL (porta `8883`) com publicação retentiva (`retain = true`) otimizada apenas para variações de nível.
4. **Supervisório Web (SCADA):** Interface estática em HTML/CSS/JS conectada via WebSockets Seguros (WSS), exibindo sinótico gráfico, volume em litros, alertas críticos (< 20%) e *Datalogger* com exportação CSV.

---

## 🛠️ Lista de Materiais (Hardware)

Para montar cada ponto de monitoramento, são necessários:

* **1x** Módulo Sensor Ultrassônico à prova d'água **JSN-SR04T** (5V)
* **1x** Microcontrolador **ESP32 DevKit V1** (30 pinos, ESP32-WROOM-32)
* **1x** Fonte de alimentação **5V / 1A** (cabo Micro-USB)
* **4x** Cabos jumper fêmea-fêmea
* **1x** Caixa hermética (grau de proteção adequado) para abrigar a placa do sensor e o ESP32

---

## 🔌 Diagrama de Pinagem

A ligação elétrica entre o módulo ultrassônico e o ESP32 é direta, conforme a tabela abaixo:

| Pino Sensor (JSN-SR04T) | Pino Placa (ESP32) | Função no Circuito | Cor Sugerida |
| :--- | :--- | :--- | :--- |
| **5V** | **VIN (5V)** | Alimentação positiva do módulo | 🔴 Vermelho |
| **TRIG (RX)** | **GPIO 26** | Disparo do pulso ultrassônico | 🟠 Laranja / Amarelo |
| **ECHO (TX)** | **GPIO 25** | Retorno do eco da onda sonora | 🟢 Verde / Azul |
| **GND** | **GND** | Referência comum (Terra) | ⚫ Preto |

---

## 📐 Instalação Física e Calibração

### Recomendações de Montagem na Tampa
* **Perpendicularidade:** Perfurar o topo da tampa de modo que a sonda fique perfeitamente perpendicular ao espelho d'água.
* **Zona Cega (~20 cm):** Manter a face do sensor acima do nível máximo da água (extravasor/ladrão) para evitar leituras inválidas dentro da zona cega do transdutor.
* **Cone Ultrassônico Livre:** Evitar tubulações, boias ou paredes muito próximas ao feixe de medição.
* **Proteção Eletrônica:** Acondicionar o ESP32 e a placa controladora do JSN-SR04T dentro de caixa hermética na parte externa.

### Calibração das Medidas no Código (`.ino`)
Com uma trena, meça a distância real da face do sensor até o fundo/saída (nível 0%) e até o nível máximo útil (nível 100%). Ajuste as constantes no firmware:

```cpp
// --- Calibração das Distâncias (em centímetros) ---
const int DISTANCIA_MAX_VAZIA = 115;   // Distância até o fundo (0% - caixa vazia)
const int DISTANCIA_MIN_CHEIA = 48;    // Distância até o topo útil (100% - caixa cheia)
const float ZONA_CEGA_MINIMA  = 10.0;  // Descarte de leituras muito próximas ao transdutor
```

---

## ⚙️ Configuração do Firmware e Broker MQTT

### 1. Dependências (Arduino IDE)
* Suporte para placas **ESP32** (`esp32 by Espressif Systems`) instalado no Gerenciador de Placas.
* Biblioteca **PubSubClient** (`by Nick O'Leary`) instalada via Gerenciador de Bibliotecas.

### 2. Credenciais de Rede e MQTT
Antes de compilar e gravar o código no ESP32, configure os parâmetros de rede e do broker (EMQX Cloud / HiveMQ Cloud):

```cpp
// --- Configurações da Rede Wi-Fi ---
const char* WIFI_SSID       = "SEU_SSID_WIFI";
const char* WIFI_PASSWORD   = "SUA_SENHA_WIFI";
const char* DEVICE_HOSTNAME = "esp32-caixa-agua-2";

// --- Configurações do Broker MQTT (TLS) ---
const char* MQTT_BROKER     = "seu-endereco-broker.emqxsl.com";
const int   MQTT_PORT       = 8883;
const char* MQTT_USER       = "seu_usuario_mqtt";
const char* MQTT_PASS       = "sua_senha_mqtt";

// --- Tópico MQTT do Reservatório ---
const char* TOPIC_NIVEL_NUM = "caixa_agua2/nivel/porcentagem";
```

### 3. Endereçamento dos Reservatórios (HUJB)

| Unidade | Reservatório | Capacidade Nominal | Tópico MQTT Publicado |
| :--- | :--- | :--- | :--- |
| **Unidade 01** | Caixa Principal (R-01) | 36.000 Litros | `caixa_agua/nivel/porcentagem` |
| **Unidade 02** | Bloco Administrativo (R-02) | 4.000 Litros | `caixa_agua2/nivel/porcentagem` |

---

## 🖥️ Supervisório Web (SCADA)

O dashboard consiste em uma página web estática (`index.html`) que pode ser executada localmente em qualquer navegador do setor ou hospedada internamente:

* **Monitoramento em Tempo Real:** Atualiza automaticamente o gráfico dos tanques e converte o percentual recebido em volume (Litros).
* **Alertas Visuais:** Sinaliza visualmente em vermelho quando o reservatório atinge nível crítico (abaixo de 20% / 25%).
* **Datalogger Histórico:** Armazena até 500 registros de leitura em memória com opção de exportação direta para planilha (`.csv`) para auditoria e manutenção preventiva.

---

## ✅ Checklist de Comissionamento em Campo

Antes de liberar o sistema para operação definitiva, valide os seguintes pontos:

- [ ] **Monitor Serial (115200 bps):** Confirmar a exibição da mensagem `[OK] Wi-Fi Conectado!`.
- [ ] **Conexão Broker MQTT:** Validar o retorno `[OK] Conectado ao MQTT!` sem códigos de erro (`rc`).
- [ ] **Aferição Física:** Conferir se a distância em centímetros lida no Serial corresponde à medição real com trena.
- [ ] **Tolerância a Falhas:** Desligar o roteador Wi-Fi por 15 segundos e confirmar se o ESP32 reconecta automaticamente à rede e ao broker sem travar.
- [ ] **Atualização no SCADA:** Verificar se o painel web recebe a mensagem retida instantaneamente ao ser aberto.

---

## 👨‍💻 Autoria e Supervisão

* **Desenvolvido por:** Expedito Reidner Alves do Nascimento — *Bacharelado em Engenharia de Controle e Automação (IFPB – Campus Cajazeiras)*
* **Supervisão Técnica:** Eng. Eletricista Arthuci Francis Pereira Lima — *Setor de Infraestrutura Física (SIF / HUJB)*
