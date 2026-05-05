/* ========================================== LOGGING ========================================== */
#define DEBUG_ESP_WIFI
#define DEBUG_ESP_PORT Serial


/* ========================================== INCLUDE ========================================== */
#include <ESP8266WiFi.h>              // Библиотека для взаимодействия платы с wi-fi сетями
#include <ESP8266WebServer.h>         // Библиотека для создания веб-сервера
#include <ESP8266HTTPClient.h>
#include <Wire.h>                     // Библиотека для работы с шиной I2C
#include <Adafruit_BME280.h>          // Библиотека для работы с датчиками bme280
#include <DNSServer.h>
#include <WiFiManager.h>
#include <ESP8266SSDP.h>
#include <aREST.h>
#include <FS.h>                       // Библиотека для SPIFFS
#include <ArduinoJson.h>              // Библиотека для обработки данных
#include <ESP8266WiFiMulti.h>         // Библиотека для работы с множеством точек досутпа
#include <GyverOLED.h>                // Библиотека для OLED экрана
#include <LiquidCrystal_I2C_mod.h>    // Библиотека для LCD экрана (МОДИФИЦИРОВАННАЯ)
#include <SoftwareSerial.h>           // Библиотека для программного UART
#include "SDS011.h"                   // Библиотека для датчика SDS011
#include <GP2YDustSensor.h>           // Библиотека для датчика SHARP_GP2Y1010AU0F
#include <Adafruit_SGP30.h>           // Библиотека для датчика SGP30
#include <Adafruit_AHTX0.h>           // Библиотека для датчика AHT21
#include "ScioSense_ENS160.h"         // Библиотека для датчика ENS160

/* ========================================== DEFINE ========================================== */
using namespace std;
#define PERIOD (5*60*1000)            // 5 минут в миллисекундах
#define SDS_RX D6                     // Пин RX для подключения SDS011 (к TX датчика)
#define SDS_TX D5                     // Пин TX для подключения SDS011 (к RX датчика)
#define SENSOR_READ_INTERVAL 100000   // Интервал чтения датчика в мс (60 секунд)
#define SHARP_VO_PIN A0               // Пин A0 для подключения аналогового выхода SHARP_GP2Y1010AU0F
#define SHARP_LED_PIN D3              // Пин D3 для подключения управления LED SHARP_GP2Y1010AU0F
#define INPUT_VOLTAGE_SHARP 5.0       // Входное напряжение на Vcc SHARP_GP2Y1010AU0F
#define SHARP_DIVIDER_FACTOR (7.16 / 4.5)    // ((R1+R2)/R2), R1=2.66, R2=4.5 для SHARP
#define SDS_TIME_MEASURING 10000      // Время на пробуждение SDS011

/* ========================================== FUNCTIONS ========================================== */
void displayPrint(const String& text, bool clear = false);
void readSDS011();                    // Новая функция для чтения SDS011

// Функция для расчета абсолютной влажности для SGP30
uint32_t getAbsoluteHumidity(float temperature, float humidity) {
  const float absoluteHumidity = 216.7f * ((humidity / 100.0f) * 6.112f * exp((17.62f * temperature) / (243.12f + temperature)) / (273.15f + temperature));
  return static_cast<uint32_t>(1000.0f * absoluteHumidity); // [mg/m^3] absoluteHumidityScaled
}


/* ========================================== VARIABLES/CONSTANTS ========================================== */
ESP8266WebServer HTTP(80);            //Web интерфейс для устройства
HTTPClient http;
WiFiClient wifiClient;
WiFiServer SERVERaREST(8080);         //aREST и сервер для него
ESP8266WiFiMulti wifiMulti;
//IPAddress myIP;                       //хранит IP адресс
GyverOLED<SSD1306_128x32, OLED_NO_BUFFER> oled;      // Объект OLED
GyverOLED<SSD1306_128x64, OLED_NO_BUFFER> oled64;    // Объект OLED без пропуска строки
LiquidCrystal_I2C lcd(0x27, 16, 2);    // Объект LCD
size_t indexAppendSsid = 0;
File fsUploadFile;

unsigned long oldmillis = PERIOD + PERIOD; //затравочное ("неправильное") значение
unsigned long when = millis();        //Таймер для отправки в БД
unsigned long sensorPageTimer;        //Таймер для отображения инф. с датчиков (осн.) на дисплее
unsigned long wifiDisplayTimer;       //Таймер для отображения инф. о подключении на дисплее

double pressure = 0;
double temp = 0;
double hum = 0;

double mmHg = 133.3;                  //величина для перевода паскалей в мм.рт.ст
const int n = 9;
const int wf = 7;                     //количество сканирируемых сетей
const int wf_configs = 20;            //количество сохраняемых элементов в памяти
int displayShowTypeWiFi = 0;          //Тип отображаемой инф. на дисплее
// 0 - информация с датчика
// 1 - информаиця о wifi (1 стр)
// 2 - информаиця о wifi (2 стр)
// 3 - информаиця о wifi (3 стр)
int currentSensorPage = 0;
// Текущая страница датчиков:
// 0 - AHT21 Temp, Hum
// 1 - PM2.5 / PM10 (SDS011)
// 2 - Sharp Dust
// 3 - SGP30 TVOC, eCO2
// 4 - ENS160 AQI, eCO2

int count_wifi = 20;                  //количество wifi сетей
int rssi[wf] = {};                    // может принимать значения от 0 до -100 дБм
int typeDevice = 3;                   // Тип найденного дисплея
// 0 - OLED
// 1 - LCD (0x27)
// 2 - LCD (0x3f)
// 3 - Ничего (default = 0x1)
String ssid[wf_configs] = {};         //массив имен сетей
String password[wf_configs] = {};     //массив паролей сетей
String myAP;                          //режим точки доступа
String mySSID;                        //флаг использования собственной точки доступа WiFi
String ssid_scan[wf] = {};
String whoami;
String Akey;
String jsonConfig = "{}";             //переменная, хранящая файл конфигурации
String ssidAP;                        // SSID точки доступа
String passwordAP = "";               // Пароль точки доступа
const int serverCount = 3;            // Максимально допустимое количество ссылок на бд,
// ограничение кол-ва полей на веб-странице = 3
String serverUrls[serverCount] = {};  // массив ссылок на бд

const char* _ssid[wf_configs] = {};
const char* _password[wf_configs] = {};

aREST rest = aREST();

// Объекты для SDS011
SoftwareSerial sdsSerial(SDS_RX, SDS_TX);
SDS011 sds;
unsigned long lastSensorRead = 0;     // Таймер для чтения SDS011
float pm25 = 0;                       // Значение PM2.5
float pm10 = 0;                       // Значение PM10
// Переменные для машины состояний SDS011
enum SdsState { SDS_IDLE, SDS_WAKING, SDS_READING };
SdsState sdsState = SDS_IDLE;
unsigned long sdsStateTimer = 0;

// Объекты датчика SHARP
GP2YDustSensor dustSensor(GP2YDustSensorType::GP2Y1010AU0F,
                          SHARP_LED_PIN,
                          SHARP_VO_PIN,
                          INPUT_VOLTAGE_SHARP, 
                          0);     // Скользящее среднее отключено
uint16_t sharpDensity = 0;        // Значения SHARP density

// Объект датчика SGP30
Adafruit_SGP30 sgp;
unsigned long lastI2CMillis = 0;

// Объекты для ENS160 + AHT21
Adafruit_AHTX0 aht21;                       // Датчик темп/влаж для компенсации ENS160
ScioSense_ENS160 ens160(ENS160_I2CADDR_1);  // ENS160 (адрес 0x53)
float aht_temp = 0;
float aht_hum = 0;
bool aht_data_valid = false;

// Код изображения для OLED экрана
static const PROGMEM uint8_t img_bitmap[] = {
  0x00, 0x00, 0x00, 0x00, 0xff, 0x7f, 0x7f, 0x66, 0x86, 0x84, 0x26, 0x26, 0x26, 0x23, 0x03, 0x13,
  0x13, 0xd3, 0xf3, 0x3e, 0x0c, 0x06, 0x03, 0x01, 0x81, 0xc1, 0xf1, 0x39, 0x3d, 0x7f, 0x1f, 0x80,
  0xff, 0x01, 0x01, 0x01, 0xff, 0x00, 0x7f, 0x7f, 0x3d, 0x39, 0xe3, 0xc7, 0x8b, 0x19, 0x11, 0xe7,
  0x8e, 0x1e, 0xe3, 0xc3, 0x81, 0x87, 0x86, 0x82, 0x03, 0x03, 0x07, 0x12, 0x02, 0xfb, 0x1f, 0x1f,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0xc0, 0x80, 0x80, 0x80, 0xc0, 0x61, 0x1b, 0x0f, 0x07, 0x02, 0x02, 0x03,
  0xc3, 0xf3, 0xbb, 0x0f, 0x06, 0x04, 0x06, 0xc7, 0x87, 0x0f, 0x1f, 0x9e, 0x6c, 0x2c, 0x00, 0xff,
  0x03, 0x00, 0x00, 0x00, 0x3f, 0xf8, 0x00, 0x3e, 0x0c, 0x06, 0x07, 0x07, 0x07, 0x0e, 0x3c, 0x46,
  0x07, 0x07, 0x81, 0x30, 0x40, 0x08, 0x10, 0x22, 0x43, 0x00, 0x18, 0x0c, 0x0f, 0xcd, 0xf8, 0xf8,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfe, 0x10, 0x18, 0x24, 0xc2, 0x80, 0x00,
  0xe4, 0x94, 0x94, 0x7c, 0xf8, 0x00, 0x30, 0x48, 0x84, 0x84, 0xff, 0x84, 0xc8, 0x78, 0x00, 0x30,
  0xf8, 0xa4, 0xa4, 0xac, 0x38, 0x00, 0x80, 0xf0, 0x8c, 0x84, 0x84, 0xfc, 0x80, 0x00, 0xfc, 0xc8,
  0x84, 0x84, 0x8c, 0x78, 0x00, 0x00, 0xe4, 0x94, 0x94, 0x7c, 0xf8, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x1f, 0x0f, 0x07, 0x86, 0x84, 0x84, 0xc4, 0x0c, 0x0c, 0x8c, 0xee, 0x77,
  0x33, 0x30, 0xf0, 0xf2, 0xf2, 0x1e, 0x1a, 0x19, 0x89, 0x8e, 0xcf, 0xce, 0xfc, 0xf0, 0xfe, 0x1f,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x3f, 0xf8, 0xf8, 0xfc, 0xcc, 0x8f, 0x8f, 0x8b, 0x1b, 0x1a, 0x1a,
  0x1a, 0x14, 0x33, 0xf3, 0xe6, 0x64, 0x64, 0x69, 0xce, 0x06, 0x86, 0x86, 0x87, 0x00, 0x00, 0x01,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe0, 0xe0, 0xe0, 0xe0, 0xe0, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x80, 0xc0, 0xe0, 0xe0, 0xe0,
  0xe0, 0xe0, 0x20, 0x00, 0x00, 0x00, 0xe1, 0xe0, 0xe0, 0xe0, 0xe0, 0xe0, 0xe1, 0xe0, 0xe3, 0xe0,
  0xe0, 0xe0, 0xe0, 0xe0, 0xe0, 0xe0, 0xe0, 0xe0, 0xe0, 0xe0, 0xe0, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0xfe, 0xff, 0xff, 0x03, 0x01, 0x01, 0xc1, 0x07, 0x0e, 0x07, 0xe1, 0xe0,
  0x00, 0x00, 0xff, 0xff, 0xff, 0x80, 0x80, 0x80, 0xff, 0xff, 0x80, 0xe0, 0x38, 0x0f, 0x01, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x1f, 0x78, 0xc0, 0x80, 0xff, 0xff, 0x80, 0x80, 0xff,
  0xff, 0x03, 0x03, 0x1f, 0xff, 0x60, 0x40, 0x80, 0x0f, 0x8f, 0x87, 0x01, 0x01, 0xff, 0xff, 0xfe,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0xe0, 0xf0, 0xf8, 0xfc, 0xfe, 0x7f, 0x1f, 0x0f, 0x07, 0x03,
  0x01, 0x00, 0x00, 0x00, 0x00, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x81, 0xc1,
  0xe1, 0xf1, 0xf9, 0x7f, 0x3f, 0x1f, 0x0f, 0x07, 0x03, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xc0, 0xe0, 0xf0, 0x7f, 0x7f, 0x7e, 0x7f, 0x3f, 0x3f,
  0x3e, 0x1e, 0x1f, 0x1f, 0x1f, 0x0f, 0x0f, 0x0f, 0x07, 0x03, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x07, 0x07, 0x0f, 0x0f, 0x0f,
  0x1f, 0x1f, 0x1f, 0x3f, 0x3f, 0x3e, 0x3c, 0x7c, 0x78, 0x79, 0xf1, 0xf0, 0xf0, 0xff, 0xff, 0xff,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xf8, 0x78,
  0x78, 0x78, 0xfc, 0xfe, 0xff, 0xff, 0xff, 0xc7, 0x83, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3c, 0x1e, 0x1f, 0x1f, 0x1f,
  0x1f, 0x3f, 0x3d, 0x3c, 0x7c, 0xf8, 0xf8, 0xf0, 0xf0, 0xe0, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x18, 0x38, 0x78, 0x78, 0xf8, 0xf8, 0xf8, 0xd8, 0x98,
  0x98, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x38, 0x78, 0xf8, 0xe0, 0xc0, 0x80, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0xc0, 0xf0, 0xf8, 0x78, 0x38, 0x38, 0x38, 0x38, 0x38,
  0x38, 0x38, 0x38, 0x38, 0xb8, 0xb8, 0xf8, 0xf8, 0xf8, 0x78, 0x78, 0x38, 0x18, 0xff, 0xff, 0xff,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x01, 0x03, 0x07, 0x0f, 0x3f, 0x7f, 0xff, 0xfe, 0xfc, 0xf8, 0xe0, 0xc0, 0x80,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0xc1, 0xff, 0xff, 0xff, 0xff, 0xff, 0x3c, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x10, 0x1c, 0x99, 0x19, 0x31,
  0x33, 0x73, 0x77, 0x07, 0x07, 0xe6, 0x4e, 0xce, 0x0e, 0x0e, 0x0c, 0x8c, 0xcf, 0x1f, 0x1f, 0xde,
  0xdc, 0xd8, 0x10, 0xd8, 0xde, 0xdf, 0xdf, 0x8f, 0x8f, 0xcc, 0xcc, 0xcc, 0xee, 0xce, 0xe6, 0x66,
  0x26, 0x67, 0x63, 0x03, 0x3b, 0x39, 0x9d, 0x0c, 0x18, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3f, 0x3f, 0x3f, 0x3f, 0x3f, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x03, 0x07, 0x1f, 0x3f, 0x3f,
  0x3f, 0x3e, 0x3c, 0x38, 0x20, 0x00, 0x1f, 0x3f, 0x3e, 0x3e, 0x3c, 0x3c, 0x7c, 0x7c, 0x7c, 0x7c,
  0x7c, 0x7c, 0x3e, 0x3e, 0x3f, 0x1f, 0x1f, 0x0f, 0x07, 0x03, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x01, 0x03, 0x03, 0x07, 0x0f, 0x0e, 0x0e, 0x1c, 0x1c, 0x03, 0x07, 0x07,
  0x07, 0x06, 0x0e, 0x70, 0x70, 0x70, 0x70, 0x60, 0x60, 0x1c, 0x1d, 0x1d, 0x1c, 0x1c, 0x1c, 0xe1,
  0xe1, 0xe1, 0xe0, 0xe1, 0xe0, 0x19, 0x1c, 0x1c, 0x1d, 0x1c, 0x1c, 0xe0, 0xe0, 0x60, 0x70, 0x70,
  0x70, 0x0e, 0x06, 0x07, 0x07, 0x03, 0x03, 0x1c, 0x1c, 0x1e, 0x0e, 0x0f, 0x07, 0x07, 0x03, 0x01,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};


/* ========================================== SETUP ========================================== */
void setup()
{
  Wire.begin();
  Serial.begin(115200);  // инициализируем последовательный порт (для отладочных целей)

  while (!Serial);
  delay(3000);
  Serial.println("\nWemos D1 mini Pro");
  Serial.println("\nI2C Scanner");

  uint8_t error;

  // Адреса дисплеев
  // 0x3C (60) - OLED
  // 0x27 - LCD
  // 0x3f - LCD (Вписать нужный)
  uint8_t scanDevice[] = {0x3C, 0x27, 0x3f, 0x1};

  Serial.println("Scanning I2C device...");

  for (int address = 0; address < 4; address++ ) {
    Wire.beginTransmission(scanDevice[address]);
    error = Wire.endTransmission();

    if (error == 0) {
      typeDevice = address;
      break;
    }
    else if (error == 4) {
      Serial.println("Unknown error");
    }
    else {
      Serial.printf("Error code: %d\n", error);
    }
  }

  if (typeDevice == 3) {
    Serial.println("I2c not detected\n");
  } else  {
    Serial.println("I2C detect done\n");
  }
  Serial.print("Display: ");
  switch (typeDevice) {
    case 0: // OLED
      {
        Serial.println("OLED (0x3C)");
        oled.init();
        oled.clear();
        oled.home();  // курсор в 0,0
        oled.println("    OLED detected  ");
        oled.println("        0x3C       ");
        break;
      }
    case 1: // LCD 1
      {
        Serial.println("LCD (0x27)");
        // Модифицированная версия библиотеки LiquidCrystal_I2C_mod.h
        lcd.setAddr(0x27);            // Адрес 0x27 для 1го случая
        lcd.begin();
        lcd.backlight();
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("LCD detected:");
        lcd.setCursor(12, 0);
        lcd.print("0x27");
        break;
      }
    case 2: // LCD 2
      {
        Serial.println("LCD (0x3f)");
        lcd.setAddr(0x3f);             // Внести адрес 0x3f для 2го случая
        lcd.begin();
        lcd.backlight();
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("LCD detected:");
        lcd.setCursor(12, 0);
        lcd.print("0x3f");             // Внести адрес 0x3f для 2го случая
        break;
      }
    case 3:
      {
        Serial.println("Display definition error (main setup) 1");
        break;
      }
  }
  displayPrint("Starting...                ");
  delay(2000);
  displayPrint("SPIFFS...                ");

  if (!SPIFFS.begin()) {
    Serial.println("Error: No SPIFFS");
    displayPrint("SPIFFS error                   ");
    return;
  }

  File f = SPIFFS.open("/f_config.txt", "r");
  if (!f)
  {
    Serial.println("ERROR: File /f_config.txt does not exist or cannot be opened");
    Serial.println("SPIFFS mount status: " + String(SPIFFS.begin() ? "OK" : "FAILED"));
    displayPrint("SPIFFS file err                ");

    f.close();
    return;
  }
  else {
    Serial.println("SUCCESS: File /f_config.txt opened successfully");
    whoami = f.readStringUntil('\n');
    if (whoami.charAt(whoami.length() - 1) == 13)
      whoami = whoami.substring(0, whoami.length() - 1);

    Akey = f.readStringUntil('\n');
    if (Akey.charAt(Akey.length() - 1) == 13)
      Akey = Akey.substring(0, Akey.length() - 1);

    ssidAP = f.readStringUntil('\n');
    if (ssidAP.charAt(ssidAP.length() - 1) == 13)
      ssidAP = ssidAP.substring(0, ssidAP.length() - 1);

    Serial.println("=== Configuration loaded successfully ===");
    Serial.print("whoami: ");
    Serial.println(whoami);
    Serial.print("Akey: ");
    Serial.println(Akey);
    Serial.print("ssidAP: ");
    Serial.println(ssidAP);
    Serial.println("=========================================");

    f.close();
  }

  HTTP_init();                        //настраиваем HTTP интерфейс
  SSDP_init();                        //запускаем SSDP сервис

  char* irc = new char[strlen("irc") + 1];
  strcpy(irc, "irc");
  rest.function(irc, irControl);      // регистрируем в aRest функции irControl
  AREST_init();                       // включаем aREST и сервер к нему

  //загрузка конфигурации
  LoadConfig();
  // Загрузка адресов серверов из памяти устройства
  loadDbUrls();
  delay(1000);


  // --- Инициализация датчика SDS011 ---
  displayPrint("Init SDS011...              ");
  sds.begin(&sdsSerial);
  // Проверка связи с датчиком: пробуждение и попытка чтения
  sds.wakeup();
  delay(3000);
  if (sds.read(&pm25, &pm10) != 0) {
    displayPrint("SDS011 init error            ");
    //while (1);
  } else {
      sds.sleep();
      Serial.println("SDS011 found");
  }

  // --- Инициализация датчика SHARP ---
  displayPrint("Init SHARP...               ");
  dustSensor.begin();
  // Коэффициент делителя: (R1 + R2) / R2 = (2.66 + 4.5) / 4.5 ≈ 1.591
  dustSensor.setCalibrationFactor(SHARP_DIVIDER_FACTOR);
  readSHARP();

  // --- Инициализация датчика SGP30 ---
  displayPrint("Init SGP30...               ");
  if (!sgp.begin()) {
    displayPrint("SGP30 init error            ");
  } else {
    Serial.print("SGP30 found. Serial #: ");
    Serial.print(sgp.serialnumber[0], HEX);
    Serial.print(sgp.serialnumber[1], HEX);
    Serial.println(sgp.serialnumber[2], HEX);
  }

  // --- Инициализация датчика AHT21 ---
  displayPrint("Init AHT21...          ");
  if (!aht21.begin()) {
    displayPrint("AHT21 init error            ");
  } else {
    Serial.println("AHT21 found.");
  }

  // --- Инициализация датчика ENS160 ---
  displayPrint("Init ENS160...          ");
  ens160.begin();
  if (!ens160.available()) {
    displayPrint("ENS160 init error            ");
  } else {
    Serial.println("ENS160 found.");
    ens160.setMode(ENS160_OPMODE_STD); // Установка стандартного режима работы
    // Опционально: установка режима "Standard" или "Low Power"
    // ens160.setMode(ENS160_OPMODE_LP); 
  }

  for (size_t i = 0; i < wf_configs; ++i) {
    if (ssid[i] != "")
    {
      count_wifi = count_wifi - 1;
    }
  }

  WiFi.persistent(false);             // Отключаем сохранение настроек Wi-Fi в flash-память ESP8266
  
  for (int i = 0; i < wf_configs; ++i)
  {
    if (_ssid[i] == "") {
      continue;
    }
    wifiMulti.addAP(_ssid[i], _password[i]);
  }
  displayPrint("Wi-Fi init...                ");

  sensorPageTimer = millis();
  displayShowTypeWiFi = 0;
  //ReinitWiFi(true); // закомментировать, чтобы ВЫКЛЮЧИТЬ WI-FI
  oldmillis = millis() % PERIOD;
  delay(500);
}


/* ========================================== LOOP ========================================== */
void loop()
{
//  // Если нет дисплея И нет конфигурации - просто ждём
//  if (typeDevice == 3 && (whoami.length() == 0)) {
//    delay(1000);
//    Serial.println("No display and no config - waiting...");
//    return;
//  }

  // 1. Чтение датчиков

  // 1.1. Чтение SGP30 и ENS160 раз в 1с, тк ВАЖНО для их корректной работы (см. даташиты)
  if (millis() - lastI2CMillis >= 1000) {
    lastI2CMillis = millis();
    readAHT21();
    readSGP30();
    readENS160();
  }

  // 1.2. Чтение остальных датчиков
  if (millis() - lastSensorRead >= SENSOR_READ_INTERVAL) {
    lastSensorRead = millis();
    
    // Запускаем процесс чтения SDS011 (неблокирующий)
    startSDS011Measurement();
    
    readSHARP();
  }

  // 1.3. Обработчик состояния SDS011 
  handleSDS011();  

  // 2. Логика переключения дисплея
  bool isWifiModeActive = (displayShowTypeWiFi >= 1 && displayShowTypeWiFi <= 3);
  if (isWifiModeActive) {
    // --- ЛОГИКА WI-FI ---
    switch (displayShowTypeWiFi) {
      case 1: // Wifi стр 1
        if (millis() - wifiDisplayTimer >= 4000) {
          wifiDisplayTimer = millis();
          displayShowTypeWiFi= 2;
          lcd_v2();
        }
        break;
      case 2: // Wifi стр 2
        if (millis() - wifiDisplayTimer >= 4000) {
          wifiDisplayTimer = millis();
          displayShowTypeWiFi= 3;
          lcd_v3();
        }
        break;
      case 3: // Wifi стр 3
        if (millis() - wifiDisplayTimer >= 4000) {
          wifiDisplayTimer = millis();
          displayShowTypeWiFi = 0; // Возврат к датчикам
          // Сбрасываем таймер сенсорной страницы, чтобы она сразу обновилась
          sensorPageTimer = millis() - 3000; 
          currentSensorPage = 0;
        }
        break;
      default:
        if (millis() - wifiDisplayTimer >= 4000) {
          Serial.println("displayShowTypeWiFi err");
        }
        break;
    }
  } else {
    // --- ЛОГИКА ДАТЧИКОВ (ПОСТРАНИЧНО) ---
    
    // Переключаем страницу датчиков каждые 3 секунды
    if (millis() - sensorPageTimer >= 3000) {
      sensorPageTimer = millis();

      // Вызываем функцию отрисовки текущей страницы
      switch (currentSensorPage) {
        case 0: showPageAHT21(); break;
        case 1: showPagePM(); break;    
        case 2: showPageSharp(); break; 
        case 3: showPageSGP30(); break; 
        case 4: showPageENS160(); break;
      }
      // Переход к следующей странице (0 -> 1 -> 2 -> 3 -> 4...)
      currentSensorPage++;
      if (currentSensorPage > 4) currentSensorPage = 0;
    }
  }

  
  // 3. Системные задачи (Wi-Fi reconnect, HTTP, aREST)
  unsigned long mls = millis();
  unsigned long mls_t = mls % PERIOD;

  if (mls_t < oldmillis)
  {
    //ReinitWiFi(false);  // закомментировать, чтобы ВЫКЛЮЧИТЬ WI-FI
    oldmillis = mls_t;
  }

  // Отправка в БД раз в минуту
  if (millis() - when >= 60000)
  {
    when = millis();
    sendJsonToDB();
    // Запускаем цикл показа Wi-Fi
    wifiDisplayTimer = millis();
    displayShowTypeWiFi = 1;
    lcd_v(); // Показываем 1ю странцу WiFi
  }
  
  HTTP.handleClient();
  delay(1);
  
  WiFiClient client = SERVERaREST.available();
  if (client) {
    while (!client.available()) {
      delay(1);
    }
    rest.handle(client);
  }
}
