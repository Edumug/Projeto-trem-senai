  #include <WiFi.h>
  #include <WiFiClientSecure.h>
  #include <HTTPClient.h>

  const char* WIFI_SSID = "SEU_WIFI";
  const char* WIFI_PASS = "SUA_SENHA";
  const String DB_URL = "https://SEU-PROJETO-default-rtdb.firebaseio.com";

  #define SENSOR_A 25
  #define SENSOR_B 26
  #define ENA 18
  #define IN1 19
  #define IN2 21

  const int VELOCIDADE = 180;          // 0-255
  const unsigned long TEMPO_PARADA = 5000;  // ms parado na estação

  String estacaoAtual = "Nenhuma";
  bool parado = false;
  unsigned long inicioParada = 0;
  unsigned long ultimaLeitura = 0;     // anti-repique (debounce)

  void enviarFirebase(String estacao, String estado) {
    if (WiFi.status() != WL_CONNECTED) return;
    WiFiClientSecure client;
    client.setInsecure();              // ok para projeto escolar
    HTTPClient http;

    // Estado atual (sobrescreve)
    http.begin(client, DB_URL + "/trem.json");
    http.addHeader("Content-Type", "application/json");
    String json = "{\"estacao\":\"" + estacao + "\",\"estado\":\"" + estado +
                  "\",\"timestamp\":" + String(millis()) + "}";
    http.PUT(json);
    http.end();

    // Histórico (adiciona item novo)
    if (estado == "parado") {
      http.begin(client, DB_URL + "/historico.json");
      http.addHeader("Content-Type", "application/json");
      http.POST("{\"estacao\":\"" + estacao + "\",\"ts\":{\".sv\":\"timestamp\"}}");
      http.end();
    }
  }

  void andar() {
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    analogWrite(ENA, VELOCIDADE);
  }

  void parar() {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
    analogWrite(ENA, 0);
  }

  void setup() {
    Serial.begin(115200);
    pinMode(SENSOR_A, INPUT_PULLUP);
    pinMode(SENSOR_B, INPUT_PULLUP);
    pinMode(ENA, OUTPUT);
    pinMode(IN1, OUTPUT);
    pinMode(IN2, OUTPUT);

    WiFi.begin(WIFI_SSID, WIFI_PASS);
    while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
    Serial.println("\nWi-Fi conectado");

    andar();
    enviarFirebase("Nenhuma", "em movimento");
  }

  void loop() {
    // Sensor NPN: LOW = metal detectado
    bool detectouA = (digitalRead(SENSOR_A) == LOW);
    bool detectouB = (digitalRead(SENSOR_B) == LOW);

    if (!parado && millis() - ultimaLeitura > 1000) {
      if (detectouA || detectouB) {
        estacaoAtual = detectouA ? "A" : "B";
        parar();
        parado = true;
        inicioParada = millis();
        ultimaLeitura = millis();
        Serial.println("Estação " + estacaoAtual);
        enviarFirebase(estacaoAtual, "parado");
      }
    }

    if (parado && millis() - inicioParada >= TEMPO_PARADA) {
      parado = false;
      ultimaLeitura = millis();
      andar();
      enviarFirebase(estacaoAtual, "em movimento");
    }
  }