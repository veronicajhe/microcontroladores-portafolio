// ETAPA 1: Filtros de señal y adquisición de datos con ESP32 (Wokwi)
//
// Señal de entrada: potenciómetro en GPIO34 (simula un sensor analógico).
// El botón "Ruido" (GPIO4) agrega ruido aleatorio a la lectura.
// El botón "Pico" (GPIO5) inyecta un valor atípico en una sola muestra.
//
// Filtros: promedio móvil, media exponencial y mediana.
// Umbrales: LED rojo (GPIO15) con umbral simple sobre la señal cruda;
// LED verde (GPIO2) con histéresis sobre la media exponencial.
//
// Salida serial en formato CSV para copiar a una hoja de cálculo:
// crudo,promedio,ema,mediana,led_simple,led_histeresis
#include <Arduino.h>
// Estudiante: Veronica Hidalgo Espinoza
// ---------- Pines ----------
const int PIN_POT        = 34;
const int PIN_BTN_RUIDO  = 4;
const int PIN_BTN_PICO   = 5;
const int PIN_LED_SIMPLE = 15;   // umbral simple (señal cruda)
const int PIN_LED_HIST   = 2;    // umbral con histéresis (señal filtrada)

// ---------- Parámetros ----------
const unsigned long T_MUESTREO = 50;    // ms entre muestras (20 Hz)
const unsigned long T_INFORME  = 100;   // ms entre líneas CSV
const int   N_PROM = 10;                // ventana del promedio móvil
const int   N_MED  = 5;                 // ventana de la mediana (impar)
const float ALFA   = 0.2;               // factor de la media exponencial
const int   UMBRAL     = 2100;          // umbral simple (cuentas)
const int   UMBRAL_ON  = 2200;          // histéresis: enciende por encima
const int   UMBRAL_OFF = 2000;          // histéresis: apaga por debajo
const int   MAX_LINEAS = 30;            // al activar el ruido, imprime este numero de lineas CSV y se detiene (0 = sin limite)
const float VMAX = 3.3;                 // voltaje de escala completa en Wokwi
                                        // (en la placa real, use el valor de su guía para 11 dB)

// ---------- Estado ----------
int restantes = -1;                     // -1 = imprime sin limite; 0 = captura completa
bool ruido = false;
bool pico  = false;
bool ledHist = false;
unsigned long tMuestreo = 0, tInforme = 0;
unsigned long tBtn1 = 0, tBtn2 = 0;
bool btn1Antes = HIGH, btn2Antes = HIGH;

// Lectura cruda con ruido y pico opcionales
int leerCrudo() {
  int v = analogRead(PIN_POT);
  if (ruido) v += random(-120, 121);
  if (pico) { v += 1200; pico = false; }
  return constrain(v, 0, 4095);
}

// Promedio móvil de N_PROM muestras con buffer circular
float promedioMovil(int x) {
  static int buf[N_PROM];
  static int idx = 0, n = 0;
  static long suma = 0;
  if (n < N_PROM) { buf[idx] = x; suma += x; n++; }
  else            { suma -= buf[idx]; buf[idx] = x; suma += x; }
  idx = (idx + 1) % N_PROM;
  return (float)suma / n;
}

// Media exponencial: y = alfa * x + (1 - alfa) * y_anterior
float mediaExponencial(int x) {
  static bool primera = true;
  static float y = 0;
  if (primera) { y = x; primera = false; }
  else         { y = ALFA * x + (1.0 - ALFA) * y; }
  return y;
}

// Mediana de las últimas N_MED muestras (ordenamiento por inserción)
int mediana(int x) {
  static int buf[N_MED];
  static int idx = 0, n = 0;
  buf[idx] = x;
  idx = (idx + 1) % N_MED;
  if (n < N_MED) n++;
  int copia[N_MED];
  for (int i = 0; i < n; i++) copia[i] = buf[i];
  for (int i = 1; i < n; i++) {
    int clave = copia[i];
    int j = i - 1;
    while (j >= 0 && copia[j] > clave) { copia[j + 1] = copia[j]; j--; }
    copia[j + 1] = clave;
  }
  return copia[n / 2];
}

// Detecta el flanco de bajada de un pulsador con antirrebote
bool flanco(int pin, bool &antes, unsigned long &t, unsigned long ahora) {
  bool ahoraEstado = digitalRead(pin);
  bool evento = (ahoraEstado == LOW && antes == HIGH && ahora - t > 50);
  if (evento) t = ahora;
  antes = ahoraEstado;
  return evento;
}

int crudo = 0, med = 0;
float prom = 0, ema = 0;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BTN_RUIDO, INPUT_PULLUP);
  pinMode(PIN_BTN_PICO, INPUT_PULLUP);
  pinMode(PIN_LED_SIMPLE, OUTPUT);
  pinMode(PIN_LED_HIST, OUTPUT);
  analogSetPinAttenuation(PIN_POT, ADC_11db);
  Serial.println("# Clase 1: filtros. Boton 1 = ruido, boton 2 = pico");
  Serial.println("crudo,promedio,ema,mediana,led_simple,led_histeresis");
}

void loop() {
  unsigned long ahora = millis();

  if (flanco(PIN_BTN_RUIDO, btn1Antes, tBtn1, ahora)) {
    ruido = !ruido;
    restantes = (ruido && MAX_LINEAS > 0) ? MAX_LINEAS : -1;   // inicia la captura al activar el ruido
    Serial.println(ruido ? "# Ruido ACTIVADO" : "# Ruido DESACTIVADO");
  }
  if (flanco(PIN_BTN_PICO, btn2Antes, tBtn2, ahora)) {
    pico = true;
    Serial.println("# Pico inyectado");
  }

  // Muestreo periódico con millis()
  if (ahora - tMuestreo >= T_MUESTREO) {
    tMuestreo = ahora;
    crudo = leerCrudo();
    prom  = promedioMovil(crudo);
    ema   = mediaExponencial(crudo);
    med   = mediana(crudo);

    // Umbral simple sobre la señal cruda
    digitalWrite(PIN_LED_SIMPLE, crudo > UMBRAL ? HIGH : LOW);

    // Umbral con histéresis sobre la señal filtrada
    if (!ledHist && ema > UMBRAL_ON)  ledHist = true;
    if (ledHist  && ema < UMBRAL_OFF) ledHist = false;
    digitalWrite(PIN_LED_HIST, ledHist ? HIGH : LOW);
  }

  // Informe CSV
  if (ahora - tInforme >= T_INFORME && restantes != 0) {
    tInforme = ahora;
    Serial.printf("%d,%.1f,%.1f,%d,%d,%d\n", crudo, prom, ema, med,
                  crudo > UMBRAL ? 1 : 0, ledHist ? 1 : 0);
    if (restantes > 0 && --restantes == 0) {
      Serial.printf("# EMA = %.0f cuentas = %.2f V = %.1f %%\n", ema, ema * VMAX / 4095.0, ema * 100.0 / 4095.0);
      Serial.println("# Captura completa. Pulse Pause, seleccione las lineas y copie. Pulse el boton Ruido para reiniciar.");
    }
  }
}
