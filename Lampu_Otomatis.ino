#define BLYNK_TEMPLATE_ID "TMPL6L6pDVJUe"
#define BLYNK_TEMPLATE_NAME "Lampu"
#define BLYNK_AUTH_TOKEN "IR54v_WtztBFNgSxB-8yoxpYoKykutSD"

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>

// ===== PIN =====
#define LDR_PIN    34
#define PIR1_PIN   14
#define PIR2_PIN   27
#define LED_PIN    2
#define BUTTON_PIN 4

char auth[] = "IR54v_WtztBFNgSxB-8yoxpYoKykutSD";
char ssid[] = "OPPO F9";
char pass[] = "20210021";

// ===== VARIABLES =====
bool manualMode     = false;
bool manualLEDState = false;
int  threshold      = 30;
unsigned long lastMotionTime    = 0;
const unsigned long motionDelay = 7000;

// --- Tombol fisik ---
bool lastButtonState = HIGH;
unsigned long lastDebounce = 0;
const unsigned long debounceDelay = 50;

// --- Reconnect ---
unsigned long lastReconnectAttempt = 0;
const unsigned long reconnectInterval = 10000; 

BlynkTimer timer;

// ===== CEK KONEKSI =====
bool isConnected() {
  return Blynk.connected();
}

// ===== RECONNECT OTOMATIS =====
void handleReconnect() {
  if (!isConnected()) {
    unsigned long now = millis();
    if (now - lastReconnectAttempt >= reconnectInterval) {
      lastReconnectAttempt = now;
      Serial.println("Mencoba reconnect ke Blynk...");
      Blynk.connect(3000);
      if (isConnected()) {
        Serial.println("Blynk TERHUBUNG kembali!");
      } else {
        Serial.println("Reconnect gagal, coba lagi nanti...");
      }
    }
  }
}

// ===== BACA TOMBOL FISIK =====
void readPhysicalButton() {
  bool currentState = digitalRead(BUTTON_PIN);

  if (currentState == LOW && lastButtonState == HIGH) {
    if (millis() - lastDebounce > debounceDelay) {
      lastDebounce = millis();

      manualMode = !manualMode;
      Serial.print("TOMBOL FISIK: Mode ");
      Serial.println(manualMode ? "MANUAL" : "OTOMATIS");

      if (manualMode) {
        digitalWrite(LED_PIN, HIGH);
        if (isConnected()) Blynk.virtualWrite(V3, 255);
        Serial.println("Manual: LED ON");
      } else {
        digitalWrite(LED_PIN, LOW);
        if (isConnected()) Blynk.virtualWrite(V3, 0);
        Serial.println("Otomatis: LED OFF, sensor aktif");
      }

      if (isConnected()) {
        Blynk.virtualWrite(V1, manualMode ? 1 : 0);
        Blynk.virtualWrite(V4, manualMode ? 255 : 0);
      }
    }
  }
  lastButtonState = currentState;
}

// ===== BACA SENSOR =====
int readLightSensor() {
  int rawValue   = analogRead(LDR_PIN);
  int percentage = map(rawValue, 100, 4095, 100, 0);
  percentage     = constrain(percentage, 0, 100);

  Serial.print("LDR Raw: ");
  Serial.print(rawValue);
  Serial.print(" | Gelap: ");
  Serial.print(percentage);
  Serial.println("%");

  return percentage;
}

// ===== KONTROL LED =====
void controlLED() {
  if (manualMode) return;

  int  lightPercent = readLightSensor();
  bool pir1         = digitalRead(PIR1_PIN);
  bool pir2         = digitalRead(PIR2_PIN);

  if (pir1) {
    lastMotionTime = millis();
    Serial.println(">>> PIR 1 DETEKSI! (Ujung Kiri) <<<");
  }
  if (pir2) {
    lastMotionTime = millis();
    Serial.println(">>> PIR 2 DETEKSI! (Ujung Atas) <<<");
  }

  bool recentMotion = (millis() - lastMotionTime) < motionDelay;
  bool isDark       = lightPercent < threshold;

  if (isDark && recentMotion) {
    digitalWrite(LED_PIN, HIGH);
    if (isConnected()) Blynk.virtualWrite(V3, 255);
    Serial.println("LED: ON (Gelap + Ada Gerakan)");
  } else {
    digitalWrite(LED_PIN, LOW);
    if (isConnected()) Blynk.virtualWrite(V3, 0);
    if (!isDark) Serial.println("LED: OFF (Terang)");
    else         Serial.println("LED: OFF (Tidak Ada Gerakan)");
  }
}

// ===== BLYNK HANDLERS =====
BLYNK_WRITE(V1) {
  manualMode = param.asInt();
  Serial.println(manualMode ? "BLYNK: Mode Manual" : "BLYNK: Mode Otomatis");

  if (manualMode) {
    digitalWrite(LED_PIN, HIGH);
    Blynk.virtualWrite(V3, 255);
  } else {
    digitalWrite(LED_PIN, LOW);
    Blynk.virtualWrite(V3, 0);
  }
  Blynk.virtualWrite(V4, manualMode ? 255 : 0);
}

BLYNK_WRITE(V2) {
  manualLEDState = param.asInt();
  if (manualMode) {
    digitalWrite(LED_PIN, manualLEDState);
    Blynk.virtualWrite(V3, manualLEDState ? 255 : 0);
    Serial.print("BLYNK LED Manual: ");
    Serial.println(manualLEDState ? "ON" : "OFF");
  } else {
    Serial.println("Mode otomatis aktif - pindah ke manual dulu!");
    Blynk.virtualWrite(V2, 0);
  }
}

BLYNK_WRITE(V5) {
  threshold = param.asInt();
  Serial.print("Threshold: ");
  Serial.print(threshold);
  Serial.println("%");
}

// ===== KIRIM DATA KE BLYNK =====
void sendSensorData() {
  if (!isConnected()) return;

  int  lightPercent = readLightSensor();
  bool pir1         = digitalRead(PIR1_PIN);
  bool pir2         = digitalRead(PIR2_PIN);
  bool ledStatus    = digitalRead(LED_PIN);

  Blynk.virtualWrite(V0, lightPercent);
  Blynk.virtualWrite(V4, manualMode ? 255 : 0);
  Blynk.virtualWrite(V5, threshold);
  Blynk.virtualWrite(V6, pir1 ? 255 : 0);
  Blynk.virtualWrite(V7, pir2 ? 255 : 0);
  Blynk.virtualWrite(V8, ledStatus ? 255 : 0);

  Serial.println("=== RINGKASAN ===");
  Serial.print("Mode   : "); Serial.println(manualMode ? "MANUAL" : "OTOMATIS");
  Serial.print("Cahaya : "); Serial.print(lightPercent); Serial.println("%");
  Serial.print("PIR 1  : "); Serial.println(pir1 ? "ADA GERAKAN" : "TIDAK ADA");
  Serial.print("PIR 2  : "); Serial.println(pir2 ? "ADA GERAKAN" : "TIDAK ADA");
  Serial.print("LED    : "); Serial.println(ledStatus ? "MENYALA" : "MATI");
  Serial.println("================\n");
}

// ===== SETUP =====
void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("=========================");
  Serial.println(" SISTEM LAMPU OTOMATIS  ");
  Serial.println("=========================");

  pinMode(LDR_PIN,    INPUT);
  pinMode(PIR1_PIN,   INPUT);
  pinMode(PIR2_PIN,   INPUT);
  pinMode(LED_PIN,    OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  digitalWrite(LED_PIN, LOW);

  // Sambungkan WiFi dulu sampai berhasil
  Serial.print("Menghubungkan ke WiFi");
  WiFi.begin(ssid, pass);
  int wifiRetry = 0;
  while (WiFi.status() != WL_CONNECTED && wifiRetry < 20) {
    delay(500);
    Serial.print(".");
    wifiRetry++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi TERHUBUNG!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
    Blynk.config(auth);
    Blynk.connect(5000); 
    if (isConnected()) {
      Serial.println("Blynk TERHUBUNG!");
    } else {
      Serial.println("Blynk gagal, lanjut offline...");
    }
  } else {
    Serial.println("\nWiFi GAGAL, lanjut offline...");
  }

  lastMotionTime       = millis();
  lastReconnectAttempt = millis();

  timer.setInterval(2000L, sendSensorData);
  timer.setInterval(500L,  controlLED);

  Serial.println("SISTEM SIAP!");
  Serial.println("=========================");
}

// ===== LOOP =====
void loop() {
  if (isConnected()) Blynk.run();
  timer.run();
  readPhysicalButton();
  handleReconnect(); 
}