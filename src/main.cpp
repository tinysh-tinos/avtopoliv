#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Wire.h>

#define SOIL_1 A0
#define SOIL_2 A1
#define LIGHT A4
#define LIGHT2 A3
#define GAS A5
#define AIR_TEMP_PIN 2   
#define SOIL_TEMP_PIN 13    
#define PUMP 4
#define WATER1 6
#define PUMP2 3

OneWire oneWireAir(AIR_TEMP_PIN);
OneWire oneWireSoil(SOIL_TEMP_PIN);
DallasTemperature airSensor(&oneWireAir);
DallasTemperature soilSensor(&oneWireSoil);

int pochva = 0;
byte pochvaState = 1;
bool voda = false;
int svet = 0;
int svet2 = 0;
bool temno = false;     
bool temno1 = false;    
bool temno2 = false;     
int gaz = 0;
bool gazOpasno = false;
float tempVozduh = 0;
float tempPochva = 0;
bool nasos = false;
bool nasos2 = false;
unsigned long lastTime = 0;
int cycleCount = 0;


#define RELAY_ON LOW
#define RELAY_OFF HIGH
#define LED_ON HIGH
#define LED_OFF LOW

#define SOIL_DRY 600
#define SOIL_WET 300
#define LIGHT_DARK 500
#define GAS_DANGER 400
#define UPDATE_TIME 5000


void chitatTemp() {
    airSensor.requestTemperatures();
    soilSensor.requestTemperatures();
    
    tempVozduh = airSensor.getTempCByIndex(0);
    tempPochva = soilSensor.getTempCByIndex(0);
    
    if (tempVozduh <= -50 || tempVozduh > 125) tempVozduh = 0;
    if (tempPochva <= -50 || tempPochva > 125) tempPochva = 0;
}


void chitatVse() {
    pochva = (analogRead(SOIL_1) + analogRead(SOIL_2)) / 2;
    
    if (pochva > SOIL_DRY) pochvaState = 0;
    else if (pochva < SOIL_WET) pochvaState = 2;
    else pochvaState = 1;

    voda = (digitalRead(WATER1) == LOW);

    svet = analogRead(LIGHT);
    svet2 = analogRead(LIGHT2);
    temno1 = (svet < LIGHT_DARK);
    temno2 = (svet2 < LIGHT_DARK);
    temno = temno1 || temno2;

    gaz = analogRead(GAS);
    gazOpasno = (gaz >= GAS_DANGER);
    
    chitatTemp();
}

void nasosVkl() { digitalWrite(PUMP, RELAY_ON); nasos = true; }
void nasosVikl() { digitalWrite(PUMP, RELAY_OFF); nasos = false; }
void nasos2Vkl() { digitalWrite(PUMP2, RELAY_ON); nasos2 = true; } 
void nasos2Vikl() { digitalWrite(PUMP2, RELAY_OFF); nasos2 = false; }

void printStatus() {
    cycleCount++;
    
    static bool headerPrinted = false;
    if (!headerPrinted) {
        Serial.println(F("time_sec,temp_air_C,temp_soil_C,soil_raw,soil_state,light1_raw,light2_raw,gas_raw,pump1,pump2,water1"));
        headerPrinted = true;
    }
    
    unsigned long seconds = millis() / 1000;
    
    Serial.print(seconds);
    Serial.print(',');
    Serial.print(tempVozduh, 1);
    Serial.print(',');
    Serial.print(tempPochva, 1);
    Serial.print(',');
    Serial.print(pochva);
    Serial.print(',');
    Serial.print(pochvaState);
    Serial.print(',');
    Serial.print(svet);
    Serial.print(',');
    Serial.print(svet2);
    Serial.print(',');
    Serial.print(gaz);
    Serial.print(',');
    Serial.print(nasos ? 1 : 0);
    Serial.print(',');
    Serial.print(nasos2 ? 1 : 0);
    Serial.print(',');
    Serial.println(digitalRead(WATER1) == LOW ? 1 : 0);
}

void setup() {
    Serial.begin(9600);
    Serial.println(F("System Start"));
    
    pinMode(PUMP, OUTPUT); digitalWrite(PUMP, RELAY_OFF);
    pinMode(PUMP2, OUTPUT); digitalWrite(PUMP2, RELAY_OFF);
    pinMode(WATER1, INPUT_PULLUP);
    
    airSensor.begin();
    soilSensor.begin();
}

void loop() {
    unsigned long now = millis();
    
    if (now - lastTime > UPDATE_TIME) {
        chitatVse();
        lastTime = now;
    }

    if (pochva > SOIL_DRY && voda && !nasos) {
        nasosVkl();
        nasos2Vkl();
    } else if ((pochva < SOIL_WET || !voda) && nasos) {
        nasosVikl();
        nasos2Vikl();
    }
    
    printStatus();
    delay(100);
}
