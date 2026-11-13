
#include <Arduino.h>

// PRACTICA 03
// Universidad Agraria del Ecuador
// Veronica Josefa Hidalgo Espinoza

const int PIN_LED1 = 18;  // LED rojo
const int PIN_LED2 = 19;  // LED amarillo
const int PIN_BTN  = 17;  // Pulsador
const int PIN_POT  = 4;   // Potenciometro

void setup() {
  Serial.begin(115200);

  // Configuracion de entradas y salidas
  pinMode(PIN_LED1, OUTPUT);
  pinMode(PIN_LED2, OUTPUT);
  pinMode(PIN_BTN, INPUT_PULLUP);
  pinMode(PIN_POT, INPUT);

  // Configuracion del ADC
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_POT, ADC_11db);

  Serial.println("================================");
  Serial.println("UNIVERSIDAD AGRARIA DEL ECUADOR");
  Serial.println("PRACTICA 03 - ENTRADAS Y SALIDAS");
  Serial.println("Veronica Josefa Hidalgo Espinoza");
  Serial.println("================================");
}

void loop() {

  // Lectura del pulsador
  bool pulsado = (digitalRead(PIN_BTN) == LOW);

  // Control de los LED
  digitalWrite(PIN_LED1, pulsado);
  digitalWrite(PIN_LED2, !pulsado);

  // Lectura del potenciometro
  int lectura = analogRead(PIN_POT);

  float voltaje = analogReadMilliVolts(PIN_POT) / 1000.0;

  // Calculo segun la guia de practica
  float voltajeGuia = lectura * 2.5 / 4095.0;

  // Resultados en el monitor serial
  Serial.println("--------------------------------");

  Serial.print("Lectura ADC: ");
  Serial.println(lectura);

  Serial.print("Voltaje ADC: ");
  Serial.print(voltaje, 3);
  Serial.println(" V");

  Serial.print("Voltaje segun guia: ");
  Serial.print(voltajeGuia, 3);
  Serial.println(" V");

  Serial.print("Pulsador: ");
  Serial.println(pulsado ? "Pulsado (LOW)" : "Suelto (HIGH)");

  Serial.print("LED rojo: ");
  Serial.println(pulsado ? "ENCENDIDO" : "APAGADO");

  Serial.print("LED amarillo: ");
  Serial.println(pulsado ? "APAGADO" : "ENCENDIDO");

  delay(500);
}
