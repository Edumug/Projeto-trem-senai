// Sensor 1 -> GPIO 25 | Sensor 2 -> GPIO 27 | Motor -> GPIO 18

#include <Arduino.h>

const int SENSOR1 = 25;
const int SENSOR2 = 27;
const int MOTOR = 18;

// PNP com divisor de tensão: detecta = HIGH
const bool SENSOR_NPN = false;

// Seu módulo liga com LOW
const bool ATIVO_EM_LOW = true;

// 0 = fica parado até reiniciar o ESP
// >0 = tempo parado em ms, depois o motor volta a ligar (ex.: 5000)
const unsigned long TEMPO_PARADA = 0;

bool ultimo1 = false;
bool ultimo2 = false;
bool motorLigado = false;
unsigned long paradoDesde = 0;

bool detectado(int pino) {
  int leitura = digitalRead(pino);
  return SENSOR_NPN ? (leitura == LOW) : (leitura == HIGH);
}

void motor(bool ligado) {
  bool nivel = ATIVO_EM_LOW ? !ligado : ligado;
  digitalWrite(MOTOR, nivel ? HIGH : LOW);
  motorLigado = ligado;
  Serial.println(ligado ? "Motor: LIGADO" : "Motor: PARADO");
}

void setup() {
  Serial.begin(115200);

  pinMode(SENSOR1, SENSOR_NPN ? INPUT_PULLUP : INPUT_PULLDOWN);
  pinMode(SENSOR2, SENSOR_NPN ? INPUT_PULLUP : INPUT_PULLDOWN);

  pinMode(MOTOR, OUTPUT);
  motor(true);
}

void loop() {
  bool s1 = detectado(SENSOR1);
  bool s2 = detectado(SENSOR2);

  // Para o motor no momento em que um sensor passa a detectar
  bool novaDeteccao1 = s1 && !ultimo1;
  bool novaDeteccao2 = s2 && !ultimo2;

  if (s1 != ultimo1) {
    Serial.println(s1 ? "Parada 1: DETECTADO" : "Parada 1: livre");
    ultimo1 = s1;
  }
  if (s2 != ultimo2) {
    Serial.println(s2 ? "Parada 2: DETECTADO" : "Parada 2: livre");
    ultimo2 = s2;
  }

  if (motorLigado && (novaDeteccao1 || novaDeteccao2)) {
    motor(false);
    paradoDesde = millis();
  }

  // Volta a ligar depois do tempo de parada (se configurado)
  if (!motorLigado && TEMPO_PARADA > 0 && millis() - paradoDesde >= TEMPO_PARADA) {
    motor(true);
  }

  delay(50);
}