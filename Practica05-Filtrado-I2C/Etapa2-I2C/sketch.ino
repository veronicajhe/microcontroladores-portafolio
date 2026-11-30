// ETAPA 2: Bus I2C, sensor ambiental y pantalla OLED en ESP32
// Parte A (ETAPA = 1): escáner de direcciones I2C.
// Parte B (ETAPA = 2): sensor ambiental y pantalla OLED SSD1306.
//// Estudiante: Veronica Hidalgo Espinoza
// En Wokwi no existe el BME280, así que se simula con el BMP180
// (temperatura y presión). En el laboratorio, cambie USAR_BME280 a 1
// para leer también la humedad.
//
// I2C del ESP32 (placa DevKit v1): SDA = GPIO21, SCL = GPIO22.
// Direcciones típicas: OLED 0x3C, BMP180 0x77, BME280 0x76 o 0x77, MPU6050 0x68.
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define ETAPA        2      // 1 = escáner I2C, 2 = sensor + OLED
#define USAR_BME280  0      // 0 = BMP180 (Wokwi), 1 = BME280 (laboratorio)

#if USAR_BME280
  #include <Adafruit_BME280.h>
  Adafruit_BME280 sensor;
  const uint8_t DIR_SENSOR = 0x76;   // si no responde, pruebe 0x77
#else
  #include <Adafruit_BMP085.h>
  Adafruit_BMP085 sensor;            // la librería BMP085 también lee el BMP180
  const uint8_t DIR_SENSOR = 0x77;
#endif

const int PIN_SDA = 21;
const int PIN_SCL = 22;
const uint8_t DIR_OLED = 0x3C;

Adafruit_SSD1306 oled(128, 64, &Wire, -1);

// ---------- Etapa 1: escáner ----------
void escanearI2C() {
  Serial.println("Escaneando bus I2C...");
  int encontrados = 0;
  for (uint8_t dir = 1; dir < 127; dir++) {
    Wire.beginTransmission(dir);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  Dispositivo encontrado en 0x%02X\n", dir);
      encontrados++;
    }
  }
  Serial.printf("Total: %d dispositivo(s)\n", encontrados);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(PIN_SDA, PIN_SCL);

#if ETAPA == 1
  // El escáner se repite cada 3 s en loop()
#else
  if (!oled.begin(SSD1306_SWITCHCAPVCC, DIR_OLED)) {
    Serial.println("No se encontro la pantalla OLED (0x3C)");
    while (true) delay(1000);
  }
#if USAR_BME280
  bool sensorOk = sensor.begin(DIR_SENSOR);
#else
  bool sensorOk = sensor.begin();      // BMP180 en 0x77
#endif
  if (!sensorOk) {
    Serial.println("No se encontro el sensor ambiental");
    while (true) delay(1000);
  }
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  Serial.println("tiempo_ms,temperatura_C,presion_hPa,humedad_%");
#endif
}

void loop() {
#if ETAPA == 1
  escanearI2C();
  delay(3000);
#else
  float temp = sensor.readTemperature();
#if USAR_BME280
  float pres = sensor.readPressure() / 100.0;      // Pa a hPa
  float hum  = sensor.readHumidity();
#else
  float pres = sensor.readPressure() / 100.0;      // Pa a hPa
  float hum  = NAN;                                 // el BMP180 no mide humedad
#endif

  Serial.printf("%lu,%.2f,%.1f,%.1f\n", millis(), temp, pres, hum);

  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setCursor(0, 0);
  oled.println("Sensor ambiental I2C");
  oled.setTextSize(2);
  oled.setCursor(0, 16);
  oled.printf("%.1f C\n", temp);
  oled.setTextSize(1);
  oled.setCursor(0, 40);
  oled.printf("Presion: %.1f hPa\n", pres);
  oled.setCursor(0, 52);
  if (isnan(hum)) oled.println("Humedad: N/D");
  else            oled.printf("Humedad: %.1f %%\n", hum);
  oled.display();

  delay(1000);
#endif
}
