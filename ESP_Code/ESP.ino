#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>
#include <ESP32Servo.h>

// ================= WIFI =================
const char* ssid = "Abdallah S21 Ultra";
const char* password = "000011110";

// ================= PINS =================
#define DHTPIN      4
#define DHTTYPE     DHT11

#define PIR_PIN     5
#define BUTTON_PIN  18

#define RELAY_PIN   19
#define BUZZER_PIN  21

#define SERVO1_PIN  22   // Garage
#define SERVO2_PIN  23   // Window

#define RED_PIN     25
#define GREEN_PIN   26
#define BLUE_PIN    27

// ================= OBJECTS =================
WebServer server(80);
DHT dht(DHTPIN, DHTTYPE);
Servo servo1;
Servo servo2;

// ================= STATES =================
int servo1Angle = 0;
int servo2Angle = 0;

int servo1Target = 0;
int servo2Target = 0;

bool relayState = false;
bool buzzerState = false;
bool autoMode = true;

float currentTemp = -1;
float currentHum = -1;
int currentPir = 0;
int currentButton = 1;

// current rgb values for status/debug
int currentR = 0;
int currentG = 0;
int currentB = 0;

// ================= TIMERS =================
unsigned long lastSensorRead = 0;
unsigned long lastBuzzerToggle = 0;
unsigned long lastServo1Step = 0;
unsigned long lastServo2Step = 0;

int buzzerStep = 0;

const unsigned long SERVO_STEP_MS = 15;

// garage auto-close after 10 sec
unsigned long garageOpenedAt = 0;
bool garageTimerStarted = false;
const unsigned long GARAGE_CLOSE_DELAY = 10000;

// window auto-close after 10 sec
unsigned long windowOpenedAt = 0;
bool windowTimerStarted = false;
const unsigned long WINDOW_CLOSE_DELAY = 10000;

// edge detection
int lastPirState = LOW;
int lastButtonReading = HIGH;

// ================= HELPERS =================
// Common anode RGB:
// 255 = full color from UI logic
// LEDC output must be inverted
void setRGB(int r, int g, int b) {
  currentR = constrain(r, 0, 255);
  currentG = constrain(g, 0, 255);
  currentB = constrain(b, 0, 255);

  ledcWrite(RED_PIN,   255 - currentR);
  ledcWrite(GREEN_PIN, 255 - currentG);
  ledcWrite(BLUE_PIN,  255 - currentB);
}

void moveServoGradually(Servo &servo, int &currentAngleRef, int targetAngle, unsigned long &lastStepTime) {
  unsigned long now = millis();

  if (now - lastStepTime < SERVO_STEP_MS) return;
  lastStepTime = now;

  if (currentAngleRef < targetAngle) {
    currentAngleRef++;
    servo.write(currentAngleRef);
  } else if (currentAngleRef > targetAngle) {
    currentAngleRef--;
    servo.write(currentAngleRef);
  }
}

void readSensors() {
  if (millis() - lastSensorRead < 1000) return;
  lastSensorRead = millis();

  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (!isnan(t)) currentTemp = t;
  if (!isnan(h)) currentHum = h;

  currentPir = digitalRead(PIR_PIN);
  currentButton = digitalRead(BUTTON_PIN);
}

void applyAutomaticLogic() {
  // ===== Temperature -> RGB =====
  // 25°C = green
  // below 25 => shift toward blue
  // above 25 => shift toward red
  int r = 0, g = 255, b = 0;

  if (currentTemp >= 0) {
    if (currentTemp < 25.0) {
      int delta = (int)((25.0 - currentTemp) * 11.0);
      delta = constrain(delta, 0, 255);
      r = 0;
      g = 255 - delta;
      b = delta;
    } else if (currentTemp > 25.0) {
      int delta = (int)((currentTemp - 25.0) * 11.0);
      delta = constrain(delta, 0, 255);
      r = delta;
      g = 255 - delta;
      b = 0;
    }
  }

  setRGB(r, g, b);

  // ===== Humidity -> Relay =====
  relayState = (currentHum >= 65.0 && currentHum >= 0);
  digitalWrite(RELAY_PIN, relayState ? HIGH : LOW);

  // ===== High temp -> Buzzer =====
  buzzerState = (currentTemp > 40.0);

  // ===== PIR -> Garage opens once, then closes after 10 sec =====
  if (lastPirState == LOW && currentPir == HIGH) {
    servo1Target = 180;
    garageOpenedAt = millis();
    garageTimerStarted = true;
    Serial.println("Garage opened");
  }
  lastPirState = currentPir;

  // ===== Button -> Window toggle =====
  int reading = digitalRead(BUTTON_PIN);

  if (lastButtonReading == HIGH && reading == LOW) {
    if (servo2Target == 0) {
      servo2Target = 180;
      windowOpenedAt = millis();
      windowTimerStarted = true;
      Serial.println("Window opened");
    } else {
      servo2Target = 0;
      windowTimerStarted = false;
      Serial.println("Window closed by button");
    }
  }

  lastButtonReading = reading;
}

void updateBuzzerPattern() {
  if (!buzzerState) {
    ledcWriteTone(BUZZER_PIN, 0);
    return;
  }

  unsigned long now = millis();
  if (now - lastBuzzerToggle < 500) return;

  lastBuzzerToggle = now;

  if (buzzerStep == 0) {
    ledcWriteTone(BUZZER_PIN, 1200);
  } else if (buzzerStep == 1) {
    ledcWriteTone(BUZZER_PIN, 800);
  } else {
    ledcWriteTone(BUZZER_PIN, 0);
  }

  buzzerStep++;
  if (buzzerStep > 2) buzzerStep = 0;
}

// ================= ROUTES =================
void handleRoot() {
  server.send(200, "text/plain", "ESP32 Smart House Running");
}

void handleStatus() {
  String json = "{";
  json += "\"temperature\":" + String(currentTemp, 1) + ",";
  json += "\"humidity\":" + String(currentHum, 1) + ",";
  json += "\"pir\":" + String(currentPir) + ",";
  json += "\"button\":" + String(currentButton) + ",";
  json += "\"relay\":" + String(relayState ? 1 : 0) + ",";
  json += "\"buzzer\":" + String(buzzerState ? 1 : 0) + ",";
  json += "\"servo1\":" + String(servo1Angle) + ",";
  json += "\"servo2\":" + String(servo2Angle) + ",";
  json += "\"auto_mode\":" + String(autoMode ? 1 : 0) + ",";
  json += "\"r\":" + String(currentR) + ",";
  json += "\"g\":" + String(currentG) + ",";
  json += "\"b\":" + String(currentB);
  json += "}";

  server.send(200, "application/json", json);
}

void handleMode() {
  if (!server.hasArg("auto")) {
    server.send(400, "text/plain", "Missing auto");
    return;
  }

  String val = server.arg("auto");
  autoMode = (val == "1" || val == "true" || val == "on");

  server.send(200, "text/plain", autoMode ? "Auto mode enabled" : "Manual mode enabled");
}

void handleRelay() {
  if (!server.hasArg("state")) {
    server.send(400, "text/plain", "Missing state");
    return;
  }

  String state = server.arg("state");
  relayState = (state == "on");
  digitalWrite(RELAY_PIN, relayState ? HIGH : LOW);

  server.send(200, "text/plain", "Relay updated");
}

void handleBuzzer() {
  if (!server.hasArg("state")) {
    server.send(400, "text/plain", "Missing state");
    return;
  }

  String state = server.arg("state");
  buzzerState = (state == "on");

  if (!buzzerState) {
    ledcWriteTone(BUZZER_PIN, 0);
  }

  server.send(200, "text/plain", "Buzzer updated");
}

void handleServo1() {
  if (!server.hasArg("angle")) {
    server.send(400, "text/plain", "Missing angle");
    return;
  }

  servo1Target = constrain(server.arg("angle").toInt(), 0, 180);

  if (servo1Target == 180) {
    garageOpenedAt = millis();
    garageTimerStarted = true;
  } else if (servo1Target == 0) {
    garageTimerStarted = false;
  }

  server.send(200, "text/plain", "Servo1 target updated");
}

void handleServo2() {
  if (!server.hasArg("angle")) {
    server.send(400, "text/plain", "Missing angle");
    return;
  }

  servo2Target = constrain(server.arg("angle").toInt(), 0, 180);

  if (servo2Target == 180) {
    windowOpenedAt = millis();
    windowTimerStarted = true;
  } else if (servo2Target == 0) {
    windowTimerStarted = false;
  }

  server.send(200, "text/plain", "Servo2 target updated");
}

void handleRGB() {
  if (!(server.hasArg("r") && server.hasArg("g") && server.hasArg("b"))) {
    server.send(400, "text/plain", "Missing r g b");
    return;
  }

  int r = server.arg("r").toInt();
  int g = server.arg("g").toInt();
  int b = server.arg("b").toInt();

  setRGB(r, g, b);
  server.send(200, "text/plain", "RGB updated");
}

// ================= SETUP =================
void setup() {
  Serial.begin(115200);
  WiFi.setSleep(false);

  pinMode(PIR_PIN, INPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(RELAY_PIN, OUTPUT);

  digitalWrite(RELAY_PIN, LOW);

  dht.begin();

  servo1.setPeriodHertz(50);
  servo2.setPeriodHertz(50);

  servo1.attach(SERVO1_PIN, 500, 2400);
  servo2.attach(SERVO2_PIN, 500, 2400);

  servo1.write(servo1Angle);
  servo2.write(servo2Angle);

  // LEDC attach
  bool okBuzzer = ledcAttach(BUZZER_PIN, 2000, 8);
  bool okR = ledcAttach(RED_PIN, 5000, 8);
  bool okG = ledcAttach(GREEN_PIN, 5000, 8);
  bool okB = ledcAttach(BLUE_PIN, 5000, 8);

  if (!okBuzzer || !okR || !okG || !okB) {
    Serial.println("LEDC attach failed");
  }

  ledcWriteTone(BUZZER_PIN, 0);
  setRGB(0, 0, 0);

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(30);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("Connected");
  Serial.print("ESP32 IP: ");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);
  server.on("/status", handleStatus);
  server.on("/mode", handleMode);
  server.on("/relay", handleRelay);
  server.on("/buzzer", handleBuzzer);
  server.on("/servo1", handleServo1);
  server.on("/servo2", handleServo2);
  server.on("/rgb", handleRGB);

  server.begin();
  Serial.println("Server started");
}

// ================= LOOP =================
void loop() {
  server.handleClient();
  yield();

  readSensors();

  if (autoMode) {
    applyAutomaticLogic();
  }

  // auto close garage after 10 sec
  if (garageTimerStarted && (millis() - garageOpenedAt >= GARAGE_CLOSE_DELAY)) {
    servo1Target = 0;
    garageTimerStarted = false;
    Serial.println("Garage closed after 10 seconds");
  }

  // auto close window after 10 sec
  if (windowTimerStarted && (millis() - windowOpenedAt >= WINDOW_CLOSE_DELAY)) {
    servo2Target = 0;
    windowTimerStarted = false;
    Serial.println("Window closed after 10 seconds");
  }

  moveServoGradually(servo1, servo1Angle, servo1Target, lastServo1Step);
  moveServoGradually(servo2, servo2Angle, servo2Target, lastServo2Step);

  updateBuzzerPattern();
}