#include <ESP32Servo.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include "web_ui.h"

const int PIN_VBAT = D1;
const int PIN_LEFT = D2;
const int PIN_RIGHT = D3;
const int PIN_SDA = D4;
const int PIN_SCL = D5;
const int PIN_BUZZER = D6;
const int PIN_IBUS = D7;
const int PIN_ESC = D10;

const char* WIFI_SSID = "ElevonFC-550";
const char* WIFI_PASS = "12345678";
const int WIFI_CH_INDEX = 6;
const int WIFI_ENTER_US = 1700;
const int WIFI_EXIT_US = 1300;


int leftCenter = 1500;
int rightCenter = 1500;
int leftDir = 1;
int rightDir = -1;
int reflexUs = 35;



const float VBAT_DIV = 5.7f;
const float VBAT_LOW = 10.5f;

const uint8_t MPU_ADDR = 0x68;
float KP_ROLL = 4.5f;               
float KD_ROLL = 0.8f;
float KP_PITCH = 5.0f;
float KD_PITCH = 0.9f;
const float MAX_ROLL_DG = 45.0f;
const float MAX_PTCH_DG = 35.0F;



HardwareSerial ibusSerial(1);
Servo esc, leftServo, rightServo;
WebServer server(80);
Preferences prefs;


uint16_t rc[14] = { 1500, 1500, 1000, 1500, 1000, 1000, 1000 };
uint32_t lastIbusMS = 0;
float vbat = 8.4f;

bool mpu0k = false;
float rollDeg = 0.0f, pitchDeg = 0.0f;
float gx0ff = 0.0f, gy0ff = 0.0f;
float rollTrimDeg = 0.0f, pitchTrimDeg = 0.0f;
float gxDps = 0.0f, gyDps = 0.0f, totalG = 1.0f;
const int LAUNCH_DONE = 2;
const int LAUNCH_IDLE = 0;
const int LAUNCH_ACTIVE = 1;
int launchState = LAUNCH_IDLE;
uint32_t launchStartMs = 0;
bool wifiMode = false;


bool updateIbus() {
  static uint8_t buf[32];
  static uint8_t idx = 0;
  bool gotFrame = false;

  while (ibusSerial.available()) {
    uint8_t b = ibusSerial.read();
    if (idx == 0 && b != 0x20) continue;
    if (idx == 1 && b != 0x40) {
      idx = (b == 0x20) ? 1 : 0;
      buf[0] = 0x20;
      continue;
    }

    buf[idx++] = b;
    if (idx == 32) {
      idx = 0;
      uint16_t calc = 0xFFFF;
      for (int i = 0; i < 30; i++) calc -= buf[i];
      uint16_t rxSum = buf[30] | (buf[31] << 8);
      if (calc == rxSum) {
        for (int ch = 0; ch < 14; ch++) {
          rc[ch] = buf[2 + ch * 2] | (buf[3 + ch * 2] << 8);
        }
        lastIbusMS = millis();
        gotFrame = true;
      }
    }
  }
  return gotFrame;
}

bool mpuWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(val);
  return (Wire.endTransmission() == 0);
}

bool readMpuRaw(int16_t &ax, int16_t &ay, int16_t &az, int16_t &gx, int16_t &gy) {

  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3b);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(MPU_ADDR, (uint8_t)14) != 14) return false;

  ax = (Wire.read() << 8) | Wire.read();
  ay = (Wire.read() << 8) | Wire.read();
  az = (Wire.read() << 8) | Wire.read();
  Wire.read();
  Wire.read();
  gx = (Wire.read() << 8) | Wire.read();
  gy = (Wire.read() << 8) | Wire.read();
  Wire.read();
  Wire.read();
  return true;
}

void initMpu() {
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);

  if (!mpuWrite(0x6B, 0x00)) {
    Serial.println("Failed to initialize MPU, back to Manual Mode");
    mpu0k = false;
    return;
  }
  mpuWrite(0x1A, 0x03);
  mpuWrite(0x1B, 0x08);
  mpuWrite(0x1C, 0x08);
  delay(100);

  long sx = 0, sy = 0;
  int16_t ax, ay, az, gx, gy;
  int samples = 0;
  for (int i = 0; i < 300; i++) {
    if (readMpuRaw(ax, ay, az, gx, gy)) {
      sx += gx;
      sy += gy;
      samples++;
    }
    delay(2);
  }

  if (samples > 0) {
    gx0ff = (float)sx / samples;
    gy0ff = (float)sy / samples;
    mpu0k = true;

    for (int i = 0; i < 2; i++) {
      digitalWrite(PIN_BUZZER, HIGH);
      delay(70);
      digitalWrite(PIN_BUZZER, LOW);
      delay(70);
    }
  }
}

void updateAttitude(float dt) {
  int16_t rawAx, rawAy, rawAz, rawGx, rawGy;
  if (!readMpuRaw(rawAx, rawAy, rawAz, rawGx, rawGy)) return;
  float ax = rawAx / 8192.0f;
  float ay = rawAy / 8192.0f;
  float az = rawAz / 8192.0f;
  totalG = sqrtf(ax * ax + ay * ay + az * az);
  gxDps = (rawGx - gx0ff) / 65.5f;
  gyDps = (rawGy - gy0ff) / 65.5f;

  float accRoll = atan2f(ay, az) * 57.2958f - rollTrimDeg;
  float accPitch = atan2(-ax, sqrtf(ay * ay + az * az)) * 57.2958f - pitchTrimDeg;

  rollDeg = 0.98f * (rollDeg + gxDps * dt) + 0.02f * accRoll;
  pitchDeg = 0.98f * (pitchDeg + gyDps * dt) + 0.02f * accPitch;
}

void computeStabilized(float targetRoll, float targetPitch, int &rollCmd, int &pitchCmd) {
  float r0ut = KP_ROLL * (targetRoll - rollDeg) - KD_ROLL * gxDps;
  float p0ut = KP_PITCH * (targetPitch - pitchDeg) - KD_PITCH * gyDps;
  rollCmd = constrain((int)r0ut, -400, 400);
  pitchCmd = constrain((int)p0ut, -400, 400);
}


void writeElevons(int rollCmd, int pitchCmd, int thrUS) {
  int leftUp = pitchCmd + rollCmd + reflexUs;
  int rightUp = pitchCmd - rollCmd + reflexUs;
  leftServo.writeMicroseconds(constrain(leftCenter + leftDir * leftUp, 1000, 2000));
  rightServo.writeMicroseconds(constrain(rightCenter + rightDir * rightUp, 1000, 2000));
  esc.writeMicroseconds(constrain(thrUS, 1000, 2000));
}

void updateBuzzer(bool failsafe, bool lowBat, bool findBeep) {

  if (failsafe || findBeep) {
    digitalWrite(PIN_BUZZER, (millis() / 200) % 2);
  } else if (lowBat) {
    digitalWrite(PIN_BUZZER, (millis() % 1200) < 120);
  } else {
    digitalWrite(PIN_BUZZER, LOW);
  }
}

void beepPattern(int count, int onMs = 70, int offMs = 70) {
  for (int i = 0; i <count; i++) {
    digitalWrite(PIN_BUZZER, HIGH);
    delay(onMs);
    digitalWrite(PIN_BUZZER, LOW);
    delay(offMs);
  }
}

void loadConfig() {
  prefs.begin("elevonfc", true);
  leftCenter = prefs.getInt("lCenter", 1500);
  rightCenter = prefs.getInt("rCenter", 1500);
  leftDir = prefs.getInt("lDir", 1);
  rightDir = prefs.getInt("rDir", -1);
  reflexUs     = prefs.getInt("reflex", 35);
  KP_ROLL      = prefs.getFloat("kpR", 4.5f);
  KD_ROLL      = prefs.getFloat("kdR", 0.8f);
  KP_PITCH     = prefs.getFloat("kpP", 5.0f);
  KD_PITCH     = prefs.getFloat("kdP", 0.9f);
  rollTrimDeg  = prefs.getFloat("rTrim", 0.0f);
  pitchTrimDeg = prefs.getFloat("pTrim", 0.0f);
  prefs.end();
}


 void saveConfig(){
  prefs.begin("elevonfc", false);
  prefs.putInt("lCenter", leftCenter);
  prefs.putInt("rCenter", rightCenter);
  prefs.putInt("lDir", leftDir);
  prefs.putInt("rDir", rightDir);
  prefs.putInt("reflex", reflexUs);
  prefs.putFloat("kpR", KP_ROLL);
  prefs.putFloat("kdR", KD_ROLL);
  prefs.putFloat("kpP", KP_PITCH);
  prefs.putFloat("kdP", KD_PITCH);
  prefs.putFloat("rTrim", rollTrimDeg);
  prefs.putFloat("pTrim", pitchTrimDeg);
  prefs.end();

 }
  

void resetConfigDefaults() {
  leftCenter = 1500;
  rightCenter = 1500;
  leftDir = 1;
  rightDir = -1;
  reflexUs = 35;
  KP_PITCH = 5.0f;
  KP_ROLL = 4.5f;
  KD_ROLL = 0.8f;
  KD_PITCH = 0.9f;
  rollTrimDeg = 0.0f;
  pitchTrimDeg = 0.0f;
  saveConfig();
}


bool calibrateMpuLevel() {
  if (!mpu0k) return false;
  long sx = 0, sy = 0;
  float sumRoll = 0.0f, sumPitch = 0.0f;
  int16_t ax, ay, az, gx, gy;
  int samples = 0;

  for (int i = 0; i < 300; i++) {
    if (readMpuRaw(ax, ay, az, gx, gy)) {
      sx += gx;
      sy += gy;
      float fax = ax / 8192.0f;
      float fay = ay / 8192.0f;
      float faz = az / 8192.0f;
      sumRoll  += atan2f(fay, faz) * 57.2958f;
      sumPitch += atan2f(-fax, sqrtf(fay * fay + faz * faz)) * 57.2958f;
      samples++;
    }
    delay(2);
  }
  if (samples == 0) return false;

  gx0ff = (float)sx / samples;
  gy0ff = (float)sy / samples;
  rollTrimDeg = sumRoll / samples;
  pitchTrimDeg = sumPitch / samples;
  rollDeg = 0.0f;
  pitchDeg = 0.0f;
  saveConfig();
  beepPattern(2, 70, 70);
  return true;
}

void handleRoot() {
  server.send_P(200, "text/html", WEB_UI_HTML);
}

void handleStatus() {
  String json = "{";
  json += "\"roll\":" + String(rollDeg, 2) + ",";
  json += "\"pitch\":" + String(pitchDeg, 2) + ",";
  json += "\"vbat\":" + String(vbat, 2) + ",";
  json += "\"mpuOk\":" + String(mpu0k ? "true" : "false") + ",";
  json += "\"wifiSw\":" + String(rc[WIFI_CH_INDEX]) + ",";
  json += "\"leftCenter\":" + String(leftCenter) + ",";
  json += "\"rightCenter\":" + String(rightCenter) + ",";
  json += "\"leftDir\":" + String(leftDir) + ",";
  json += "\"rightDir\":" + String(rightDir) + ",";
  json += "\"reflexUs\":" + String(reflexUs) + ",";
  json += "\"kpRoll\":" + String(KP_ROLL, 2) + ",";
  json += "\"kdRoll\":" + String(KD_ROLL, 2) + ",";
  json += "\"kpPitch\":" + String(KP_PITCH, 2) + ",";
  json += "\"kdPitch\":" + String(KD_PITCH, 2) + ",";
  json += "\"rc\":[" + String(rc[0]) + "," + String(rc[1]) + "," + String(rc[2]) + ","
        + String(rc[3]) + "," + String(rc[4]) + "," + String(rc[5]) + "," + String(rc[6]) + "]";
  json += "}";
  server.send(200, "application/json", json);
}

void handleServoUpdate() {
  if (server.hasArg("l"))  leftCenter  = constrain(server.arg("l").toInt(), 1300, 1700);
  if (server.hasArg("r"))  rightCenter = constrain(server.arg("r").toInt(), 1300, 1700);
  if (server.hasArg("rx")) reflexUs    = constrain(server.arg("rx").toInt(), 0, 100);
  if (server.hasArg("ld")) leftDir     = (server.arg("ld").toInt() < 0) ? -1 : 1;
  if (server.hasArg("rd")) rightDir    = (server.arg("rd").toInt() < 0) ? -1 : 1;
  writeElevons(0, 0, 1000);
  server.send(200, "application/json", "{\"ok\":true}");
}

void handlePidUpdate() {
  if (server.hasArg("kpr")) KP_ROLL  = constrain(server.arg("kpr").toFloat(), 0.0f, 20.0f);
  if (server.hasArg("kdr")) KD_ROLL  = constrain(server.arg("kdr").toFloat(), 0.0f, 10.0f);
  if (server.hasArg("kpp")) KP_PITCH = constrain(server.arg("kpp").toFloat(), 0.0f, 20.0f);
  if (server.hasArg("kdp")) KD_PITCH = constrain(server.arg("kdp").toFloat(), 0.0f, 10.0f);
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleCalibrate() {
  bool ok = calibrateMpuLevel();
  server.send(200, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
}

void handleSave() {
  saveConfig();
  beepPattern(2, 50, 50);
  server.send(200, "application/json", "{\"ok\":true}");
}

void handleReset() {
  resetConfigDefaults();
  writeElevons(0, 0, 1000);
  beepPattern(3, 50, 50);
  server.send(200, "application/json", "{\"ok\":true}");
}

void startWifiPortal() {
  wifiMode = true;
  writeElevons(0, 0, 1000);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(WIFI_SSID, WIFI_PASS);
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/servo", HTTP_GET, handleServoUpdate);
  server.on("/api/pid", HTTP_GET, handlePidUpdate);
  server.on("/api/calibrate", HTTP_POST, handleCalibrate);
  server.on("/api/save", HTTP_POST, handleSave);
  server.on("/api/reset", HTTP_POST, handleReset);
  server.begin();

  beepPattern(3, 60, 60);
  Serial.print("Wi-Fi Portal ON -> http://");
  Serial.println(WiFi.softAPIP());

}

void stopWifiPortal() {
  server.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_OFF);
  wifiMode = false;
  beepPattern(1, 150, 50);
  Serial.println("Wi-Fi Portal OFF -> Flight Mode");
}




void setup() {
  Serial.begin(115200);
  pinMode(PIN_BUZZER, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  loadConfig();
  ibusSerial.begin(115200, SERIAL_8N1, PIN_IBUS, -1);
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);

  esc.setPeriodHertz(50);
  leftServo.setPeriodHertz(50);
  rightServo.setPeriodHertz(50);

  esc.attach(PIN_ESC, 1000, 2000);
  leftServo.attach(PIN_LEFT, 1000, 2000);
  rightServo.attach(PIN_RIGHT, 1000, 2000);

  writeElevons(0, 0, 1000);
  WiFi.mode(WIFI_OFF);
  initMpu();
  Serial.println("ElevonFC 550 v2.5 Ready");
}

void loop() {
  updateIbus();

  static uint32_t lastLoopUs = micros();
  uint32_t nowUs = micros();

  static uint32_t lastBatMs = 0;
  if (millis() - lastBatMs >= 500) {
    lastBatMs = millis();
    vbat = (analogReadMilliVolts(PIN_VBAT) / 1000.0f) * VBAT_DIV;
  }
  bool failsafe = (millis() - lastIbusMS) > 500;

   if (!wifiMode && !failsafe && rc[WIFI_CH_INDEX] > WIFI_ENTER_US && rc[2] < 1100) {
    startWifiPortal();
  }
  if (wifiMode) {
    server.handleClient();
    esc.writeMicroseconds(1000);
    if (nowUs - lastLoopUs >= 20000) {
      float dt = (nowUs - lastLoopUs) * 1e-6f;
      lastLoopUs = nowUs;
      if (mpu0k) updateAttitude(dt);
    }
    if (!failsafe && rc[WIFI_CH_INDEX] < WIFI_EXIT_US) {
      stopWifiPortal();
      lastLoopUs = micros();
    }
    return;
  }

  if (nowUs - lastLoopUs < 5000) return;
  float dt = (nowUs - lastLoopUs) * 1e-6f;
  lastLoopUs = nowUs;
  if (mpu0k) updateAttitude(dt);
  bool lowBat = (vbat > 4.0f && vbat < VBAT_LOW);
  bool findBeep = (rc[5] > 1600);
  updateBuzzer(failsafe, lowBat, findBeep);

  int rollCmd = 0, pitchCmd = 0, thrUS = 1000;

  if (failsafe) {
    if (mpu0k) computeStabilized(0.0f, 3.0f, rollCmd, pitchCmd);
    thrUS = 1000;
  } else {
    thrUS = (int)rc[2];
    int modeSw = rc[4];
    if (!mpu0k || modeSw < 1300) {
      launchState = LAUNCH_IDLE;
      rollCmd = (int)rc[0] - 1500;
      pitchCmd = (int)rc[1] - 1500;
    } else if (modeSw < 1700) {

      launchState = LAUNCH_IDLE;
      float targetRoll = ((int)rc[0] - 1500) / 500.0f * MAX_ROLL_DG;
      float targetPitch = ((int)rc[1] - 1500) / 500.0f * MAX_PTCH_DG;
      computeStabilized(targetRoll, targetPitch, rollCmd, pitchCmd);
    } else {
      if (launchState == LAUNCH_IDLE) {
        computeStabilized(0.0f, 0.0f, rollCmd, pitchCmd);
        if (thrUS > 1350 && totalG > 1.8f) {
          launchState = LAUNCH_ACTIVE;
          launchStartMs = millis();
        }
        } else if (launchState == LAUNCH_ACTIVE) {
          computeStabilized(0.0f, 12.0f, rollCmd, pitchCmd);
          thrUS = max(thrUS, 1650);
          if (millis() - launchStartMs > 2500) launchState = LAUNCH_DONE;
        } else {
          float targetRoll = ((int)rc[0] - 1500) / 500.0f * MAX_ROLL_DG;
          float targetPitch = ((int)rc[1] - 1500) / 500.0f * MAX_PTCH_DG;
          computeStabilized(targetRoll, targetPitch, rollCmd, pitchCmd);
        }
      }
    }


    writeElevons(rollCmd, pitchCmd, thrUS);

    static uint32_t lastPrintMS = 0;
    if (millis() - lastPrintMS >= 100) {
      lastPrintMS = millis();
      Serial.printf("IMU: %d R:%1.1f P:%.1f G:%.2f SWP:%u FS:%d  V:%.2f\n", mpu0k, rollDeg, pitchDeg, totalG, rc[4], failsafe, vbat);
    }
  }

