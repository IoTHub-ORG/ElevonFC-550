#include <ESP32Servo.h>

const int PIN_VBAT = D1;
const int PIN_LEFT = D2;
const int PIN_RIGHT = D3;
const int PIN_BUZZER = D6;
const int PIN_IBUS = D7;
const int PIN_ESC = D10;


const int LEFT_DIR = 1;
const int RIGHT_DIR = -1;
const int REFLEX_US = 35;
const float VBAT_DIV = 3.0f;
const float VBAT_LOW = 7.0f;

HardwareSerial ibusSerial(1);
Servo esc, leftServo, rightServo;

uint16_t rc[14] = {1500, 1500, 1000, 1500, 1000, 1000};
uint32_t lastIbusMS = 0;
float vbat = 8.4f;

bool updateIbus() {
    static uint8_t buf[32];
    static uint8_t idx = 0;
    bool gotFrame = false;

    while (ibusSerial.available()){
        uint8_t b = ibusSerial.read();
        if (idx == 0 && b != 0x20) continue;
        if (idx ==1 && b !=0x40) {
            idx = (b == 0x20) ? 1 : 0;
            buf[0] = 0x20;
            continue;

        }

        buf[idx++] = b;
        if (idx == 32) {
            idx = 0;
            uint16_t calc = 0xFFFF;
            for (int i = 0; i < 30; i++) calc -= buf[i];
            uint16  _t rxSum = buf[30] | (buf[31] << 8);
             if(calc ==rxSum){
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

void writeElevons(int rollCmd, int pitchCmd, int thrUS) {
    int leftUp = pitchCmd + rollCmd + REFLEX_US;
    int rightUp = pitchCmd - rollCmd + REFLEX_US;
    leftServo.writeMicroseconds(constrain(1500 + LEFT_DIR * leftUp, 1000, 2000));
    rightServo.writeMicroseconds(constrain(1500 + RIGHT_DIR * rightUp, 1000, 2000));
    esc.writeMicroseconds(constrain(thrUS, 1000, 2000));
}

void updateBuzzer(bool failsafe, bool lowBat, bool findBeep) {

    if (failsafe || findBeep) {
        digitalWrite(PIN_BUZZER, (millis() / 200) % 2);
        } else if (lowBat) {
            digitalWrite(PIN_BUZZER, (millis() / 1000) % 2);
            digitalWrite(PIN_BUZZER, (millis() % 1200)< 120 );
        } else {
            digitalWrite(PIN_BUZZER, LOW);

        }
     }

     void setup() {
        Serial.begin(115200);
        pinMode(PIN_BUZZER, OUTPUT);
        digitalWrite(PIN_BUZZER, LOW);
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
        Serial.println("ElecvonFC 550 v1.0 Ready");

     }

     void loop() {
        updateIbus();

        static uint32_t lastBatMs = 0;
        if(millis() - lastBatMs >=500) {
        lastBatMs = millis();
        vbat = (analogReadMilliVolts(PIN_VBAT) / 1000.0f) * VBAT_DIV;
     }

    bool failsafe = (millis()- lastIbusMS) > 500;
    bool lowBat = (vbat>4.0f && vbat < VBAT_LOW);
    bool findBeep = (rc[5] > 1600);

    if (failsafe || findBeep){
        digitalWrite(PIN_BUZZER, (millis() / 200) % 2);
    } else if (lowBat){
        digitalWrite(PIN_BUZZER, (millis() % 1200) < 120);
    } else {
        digitalWrite(PIN_BUZZER, LOW);
    }

    if(failsafe) {
        writeElevons(0, 0, 1000);
    } else {
        int rollCmd = rc[0] - 1500;
        int pitchCmd = rc[1] - 1500;
        int thrUS = rc[2];
        writeElevons(rollCmd, pitchCmd, thrUS);
    }

    static uint32_t lastPrintMS = 0;
    if (millis() - lastPrintMS > 100) {
        lastPrintMS = millis();
        Serial.printf("FS: %d,CH1:%u CH2:%u CH3:%u VBAT: %.2fV\n", failsafe, rc[0], rc[1], rc[2], vbat);
    }
 }