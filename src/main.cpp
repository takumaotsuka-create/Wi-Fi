#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <LittleFS.h>

const char *ssid = "ESP32AP-TEST";
const char *pass = "12345678";
const IPAddress ip(192, 168, 123, 123);
const IPAddress subnet(255, 255, 255, 0);

const int rgbLedPin = 8; 
WebServer server(80);

bool isFireflyMode = false;
int fireflyBrightness = 0;
int fireflyStep = 1;
unsigned long lastFireflyUpdate = 0;

void setup() {
  Serial.begin(115200);
  delay(1000);

  if (!LittleFS.begin(true)) {
    Serial.println("LittleFSのマウントに失敗しました");
    return;
  }

  Serial.println("\nアクセスポイント(AP)として起動中...");
  WiFi.softAPConfig(ip, ip, subnet);
  WiFi.softAP(ssid, pass);

  neopixelWrite(rgbLedPin, 0, 50, 0); 
  Serial.print("ESP32の固定IPアドレス: ");
  Serial.println(WiFi.softAPIP());
  
  if (MDNS.begin("my-esp32")) {
    Serial.println("mDNS起動！ 👉 http://my-esp32.local");
  }

  server.serveStatic("/", LittleFS, "/index.html");

  server.on("/red", []() { isFireflyMode = false; neopixelWrite(rgbLedPin, 50, 0, 0); server.send(200, "text/plain", "OK"); });
  server.on("/green", []() { isFireflyMode = false; neopixelWrite(rgbLedPin, 0, 50, 0); server.send(200, "text/plain", "OK"); });
  server.on("/blue", []() { isFireflyMode = false; neopixelWrite(rgbLedPin, 0, 0, 50); server.send(200, "text/plain", "OK"); });
  server.on("/off", []() { isFireflyMode = false; neopixelWrite(rgbLedPin, 0, 0, 0); server.send(200, "text/plain", "OK"); });

  server.on("/custom", []() {
    isFireflyMode = false; 
    int r = server.arg("r").toInt() / 5;
    int g = server.arg("g").toInt() / 5;
    int b = server.arg("b").toInt() / 5;
    neopixelWrite(rgbLedPin, r, g, b); 
    server.send(200, "text/plain", "OK");
  });

  server.on("/firefly", []() {
    isFireflyMode = true; 
    server.send(200, "text/plain", "OK");
  });

  server.begin();
  Serial.println("サーバー起動完了！");
}

void loop() {
  server.handleClient();

  if (isFireflyMode) {
    unsigned long currentMillis = millis(); 
    if (currentMillis - lastFireflyUpdate > 30) {
      lastFireflyUpdate = currentMillis;
      fireflyBrightness += fireflyStep;
      if (fireflyBrightness >= 50 || fireflyBrightness <= 0) {
        fireflyStep = -fireflyStep; 
      }
      int r = (40 * fireflyBrightness) / 50;
      int g = (50 * fireflyBrightness) / 50;
      neopixelWrite(rgbLedPin, r, g, 0);
    }
  }
  delay(2); 
}