// ============================================================
// CÓDIGO PARA EMPEZAR · Intérprete de comandos por puerto serial
// Programación y Manejo de Microcontroladores · UAE
// ESP32 DevKit v1 en Wokwi
// ETAPA 1: eco de línea | ETAPA 2: LED ON/OFF | ETAPA 3: completo
// Cambie el número de la línea #define ETAPA según la etapa que va a probar.
// ============================================================
#define ETAPA 3
// Estudiante: Veronica Josefa Hidalgo Espinoza
const int PIN_LED   = 15;   // LED rojo
const int PIN_MOTOR = 4;    // LED verde: el brillo simula la velocidad del motor (PWM)
const int PIN_NTC   = 34;   // sensor de temperatura NTC
const int PWM_FREQ  = 5000;
const int PWM_RES   = 8;    // 0 a 255
const float BETA    = 3950.0;

String linea = "";
bool ledEncendido = false;
int motorPct = 0;

// ---------- PWM compatible con core 2.x y 3.x ----------
void pwmIniciar() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_MOTOR, PWM_FREQ, PWM_RES);
#else
  ledcSetup(0, PWM_FREQ, PWM_RES);
  ledcAttachPin(PIN_MOTOR, 0);
#endif
}

void pwmEscribir(int duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_MOTOR, duty);
#else
  ledcWrite(0, duty);
#endif
}

// ---------- Temperatura del NTC en °C ----------
float leerTemperatura() {
  int a = analogRead(PIN_NTC);
  if (a <= 0 || a >= 4095) return NAN;
  return 1.0 / (log(1.0 / (4095.0 / a - 1.0)) / BETA + 1.0 / 298.15) - 273.15;
}

bool esNumero(const String &s) {
  if (s.length() == 0) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    if (!isDigit(s[i])) return false;
  }
  return true;
}

// ---------- Interpreta una línea completa ----------
void procesar(String l) {
#if ETAPA == 1
  // Etapa 1: eco. Se muestra la línea tal como llegó, entre corchetes.
  Serial.println("[" + l + "] longitud=" + String(l.length()));
  return;
#endif

  l.trim();
  l.toUpperCase();
  if (l.length() == 0) return;

  int e = l.indexOf(' ');
  String cmd = (e < 0) ? l : l.substring(0, e);
  String arg = (e < 0) ? "" : l.substring(e + 1);
  arg.trim();

  if (cmd == "LED" && arg == "ON") {
    ledEncendido = true;
    digitalWrite(PIN_LED, HIGH);
    Serial.println("OK LED ON");
  } else if (cmd == "LED" && arg == "OFF") {
    ledEncendido = false;
    digitalWrite(PIN_LED, LOW);
    Serial.println("OK LED OFF");
  }
#if ETAPA >= 3
  else if (cmd == "GET" && arg == "TEMP") {
    float t = leerTemperatura();
    if (isnan(t)) Serial.println("ERR SENSOR");
    else Serial.println("TEMP " + String(t, 1) + " C");
  } else if (cmd == "MOTOR") {
    // TODO (reto): implemente MOTOR n, con n de 0 a 100.
    //  1. Si arg no es un número (esNumero), responda "ERR ARGUMENTO".
    //  2. Si el valor es mayor que 100, responda "ERR RANGO".
    //  3. Si es válido: guarde motorPct, llame pwmEscribir(map(v, 0, 100, 0, 255))
    //     y responda "OK MOTOR n".
    if (!esNumero(arg)) {
  Serial.println("ERR ARGUMENTO");
} else {
  long v = arg.toInt();
  if (v > 100) {
    Serial.println("ERR RANGO");
  } else {
    motorPct = v;
    pwmEscribir(map(v, 0, 100, 0, 255));
    Serial.println("OK MOTOR " + String(v));
  }
}
  } else if (cmd == "STATUS") {
    Serial.println(String("LED=") + (ledEncendido ? "ON" : "OFF") + " MOTOR=" + String(motorPct));
  } else if (cmd == "HELP") {
    Serial.println("Comandos: LED ON | LED OFF | GET TEMP | MOTOR 0-100 | STATUS | HELP");
  }
#endif
  else {
    Serial.println("ERR COMANDO");
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LOW);
  pwmIniciar();
  pwmEscribir(0);
  analogSetPinAttenuation(PIN_NTC, ADC_11db);
  Serial.println("Listo. Escriba un comando y pulse Enter. (HELP en la etapa 3)");
}

// Lectura sin bloqueo: se acumulan caracteres hasta recibir el fin de línea.
void loop() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n') {
      procesar(linea);
      linea = "";
    } else {
      linea += c;
    }
  }
}
