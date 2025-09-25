#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <AntaresESPMQTT.h>
#include "DHT.h"

// ===================== KONFIGURASI =====================
#define ACCESSKEY     "4ec9ff126a7e6a6d:702e05a3beba0913"
#define PROJECT_NAME  "tambah"
#define DEVICE_NAME   "coba"

const char* ssid     = "m";          // Ganti dengan SSID WiFi
const char* password = "12345678";   // Password WiFi

#define DHTPIN        D4             // Pin DHT11
#define DHTTYPE       DHT11
#define PIR_PIN       D5             // Pin PIR sensor
#define LED_PIN       D1             // Pin LED eksternal

const unsigned long PUBLISH_INTERVAL = 5000; // kirim ke Antares setiap 5 detik

// ===================== OBJEK ===========================
AntaresESPMQTT antares(ACCESSKEY);
ESP8266WebServer server(80);
DHT dht(DHTPIN, DHTTYPE);

unsigned long lastPublish = 0;
int motion_state = LOW;//status awal sensor pir
float temperature = 0;//nilai awal sensor untuk suhu
float humidity = 0;//nilai awal sensor untuk kelembapan
bool ledState = LOW;
//float potensiodigital = map(0,10000,0,360);

// ===================== FUNGSI ==========================
//web page
String htmlPage() {
  String page = "<!DOCTYPE html><html><head>";
  page += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  page += "<title>ESP8266 Status</title>";
  page += "<style>";
  page += "body{font-family:Helvetica;text-align:center;margin-top:40px;}";
  page += ".data{font-size:20px;margin:10px;}";
  page += ".on{color:green;font-weight:bold;} .off{color:red;font-weight:bold;}";
  page += "</style></head><body>";
  page += "<h1>NodeMCU Status</h1>";
  page += "<p class='data'>WiFi: <b>" + String(ssid) + "</b></p>";
  page += "<p class='data'>IP Address: " + WiFi.localIP().toString() + "</p>";
  page += "<p class='data'>Koneksi: <span id='wifi'></span></p>";
  page += "<p class='data'>Suhu: <span id='temp'></span> °C</p>";
  page += "<p class='data'>Kelembapan: <span id='hum'></span> %</p>";
  page += "<p class='data'>PIR: <span id='pir'></span></p>";
  page += "<p class='data'>LED: <span id='led'></span></p>";
  page += "<script>";
  page += "async function update(){";
  page += "let res=await fetch('/status');";
  page += "let d=await res.json();";
  page += "document.getElementById('wifi').innerHTML=d.wifi;";
  page += "document.getElementById('temp').innerHTML=d.temp;";
  page += "document.getElementById('hum').innerHTML=d.hum;";
  page += "document.getElementById('pir').innerHTML=d.motion?'Gerakan Terdeteksi':'Tidak Ada Gerakan';";
  page += "document.getElementById('pir').className=d.motion?'on':'off';";
  page += "document.getElementById('led').innerHTML=d.led?'ON':'OFF';";
  page += "document.getElementById('led').className=d.led?'on':'off';";
  page += "}";
  page += "setInterval(update,1000);update();";
  page += "</script></body></html>";
  return page;
}

void handleRoot() {
  server.send(200, "text/html", htmlPage());
}

void handleStatus() {
  String json = "{";
  json += "\"wifi\":\"" + String(WiFi.status() == WL_CONNECTED ? "Terhubung" : "Terputus") + "\",";
  json += "\"temp\":" + String(temperature,3) + ","; //misal nilai nya 80,88885. Angka 1 fungsinya merubah 80,88 jadi 80,888
  json += "\"hum\":" + String(humidity,1) + ",";
  json += "\"motion\":" + String(motion_state) + ",";
  json += "\"led\":" + String(ledState ? 1 : 0);
  json += "}";
  server.send(200, "application/json", json);
}

void handleNotFound() {
  server.send(404, "text/plain", "Not found");
}

// ===================== SETUP ===========================
void setup() {
  Serial.begin(115200);
  delay(10);

  antares.setDebug(true);
  antares.wifiConnection(ssid, password);//cara antares
  antares.setMqttServer();
  wifi.begin(ssid,password);//cara umum 
  pinMode(PIR_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  dht.begin();

  Serial.print("Menghubungkan ke WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  //menghubungkan ke wifi
  //................
  Serial.println();
  Serial.print("WiFi Terhubung, IP: ");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);
  server.on("/status", handleStatus);
  server.onNotFound(handleNotFound);
  server.begin();
}

// ===================== LOOP ============================
void loop() {
  server.handleClient();//supaya browser tau yang minta itu esp8266
  antares.checkMqttConnection();//menyambungkan antares ke esp


  // Baca sensor
  motion_state = digitalRead(PIR_PIN);//misal nilai pin sensor pir itu high atau satu, maka nilai dari motion state akan berubah dari low menjadi high
  humidity = dht.readHumidity();//nilai humidity yang awalnya 0, akan berubah sesuai nilai asli dari sensor
  temperature = dht.readTemperature();//nilai temperatur yang awalnya 0, akan berubah sesuai nilai asli dari sensor

  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("⚠ Gagal membaca DHT");
    return;
  }

  // Kontrol LED
  if (motion_state == HIGH && temperature >= 25) {
    digitalWrite(LED_PIN, HIGH);
    ledState = true;//led=on
  } else {
    digitalWrite(LED_PIN, LOW);
    ledState = false;//led=off
  }
//misal millis 6000
  // Kirim ke Antares setiap 5 detik
  // 5001 - 0 = 5001
  //5001 >= 5000
  //5001 
  //5001
  if (millis() - lastPublish >= PUBLISH_INTERVAL) {
    lastPublish = millis();//5001
    antares.add("temperature", temperature);
    antares.add("humidity", humidity);
    antares.add("motion", motion_state);
    antares.add("led", ledState);
    antares.publish(PROJECT_NAME, DEVICE_NAME);//publish data sesuai nama project dan device
    Serial.println("✅ Data terkirim ke Antares");
  }

  delay(200);
}
