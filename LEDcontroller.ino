#include <FastLED.h>
#include <BluetoothSerial.h>
#include <Preferences.h>
#include "effects.h" // Подключаем наш новый файл с эффектами

// Конфигурация пинов
#define LED_PIN     13     
#define LED_TYPE    WS2812B
#define COLOR_ORDER GRB

CRGB leds[NUM_LEDS];
BluetoothSerial SerialBT;
Preferences prefs; 

String inputString = "";
bool stringComplete = false;

// Глобальные переменные состояния (теперь некоторые из них extern)
bool isOn = true;
int currentEffect = 0;
int soundLevel = 0;
int currentBrightness = 150;
int currentR = 255;
int currentG = 255;
int currentB = 255;

void setup() {
  Serial.begin(115200);
  SerialBT.begin("SmartLED_ESP32"); 
  
  prefs.begin("led_config", false);
  
  isOn = prefs.getBool("power", true);
  currentEffect = prefs.getInt("effect", 0);
  currentBrightness = prefs.getInt("brightness", 150);
  currentR = prefs.getInt("r", 255);
  currentG = prefs.getInt("g", 255);
  currentB = prefs.getInt("b", 255);
   
  FastLED.addLeds<LED_TYPE, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS).setCorrection(TypicalLEDStrip);
  FastLED.setBrightness(currentBrightness);
  
  if (isOn) {
    if (currentEffect == 0) {
      fill_solid(leds, NUM_LEDS, CRGB(currentR, currentG, currentB));
      FastLED.show();
    }
  } else {
    FastLED.clear(true);
  }
  
  Serial.println("ESP32 запущена. Модульная система загружена.");
}

void loop() {
  while (SerialBT.available()) {
    char inChar = (char)SerialBT.read();
    if (inChar == '\n') { stringComplete = true; break; }
    inputString += inChar;
  }

  if (stringComplete) {
    parseCommand(inputString);
    inputString = "";
    stringComplete = false;
  }

  // Вызов функции из файла effects.cpp
  if (isOn && currentEffect > 0) {
    // Звуковые эффекты занимают ID с 25 по 29
    if (currentEffect >= 26 && currentEffect <= 32) {
       runSoundEffect(currentEffect, soundLevel); 
    } else {
       runEffect(currentEffect);
    }
  }
}

void parseCommand(String cmd) {
  if (cmd.startsWith("CLR:")) {
    currentEffect = 0; 
    isOn = true;
    
    prefs.putBool("power", true);
    prefs.putInt("effect", 0);
    
    int firstComma = cmd.indexOf(',');
    int secondComma = cmd.indexOf(',', firstComma + 1);
    currentR = cmd.substring(4, firstComma).toInt();
    currentG = cmd.substring(firstComma + 1, secondComma).toInt();
    currentB = cmd.substring(secondComma + 1).toInt();
    
    prefs.putInt("r", currentR);
    prefs.putInt("g", currentG);
    prefs.putInt("b", currentB);

    fill_solid(leds, NUM_LEDS, CRGB(currentR, currentG, currentB));
    FastLED.show();
  } 
  
  else if (cmd.startsWith("EFF:")) {
    currentEffect = cmd.substring(4).toInt(); 
    isOn = true;
    
    prefs.putInt("effect", currentEffect);
    prefs.putBool("power", true);
  }

  else if (cmd.startsWith("SND:")) {
    soundLevel = constrain(cmd.substring(4).toInt(), 0, 255);
    Serial.print("Получен звук: ");
    Serial.println(soundLevel);
  }

  else if (cmd.startsWith("PWR:")) {
    String powerState = cmd.substring(4);
    isOn = (powerState == "1");
    
    prefs.putBool("power", isOn);
    
    if (!isOn) FastLED.clear(true);
    else if (currentEffect == 0) {
      fill_solid(leds, NUM_LEDS, CRGB(currentR, currentG, currentB));
      FastLED.show();
    }
  }
  else if (cmd.startsWith("BRT:")) {
      currentBrightness = constrain(cmd.substring(4).toInt(), 0, 255); 
      prefs.putInt("brightness", currentBrightness);
      FastLED.setBrightness(currentBrightness);
      
      if (isOn && currentEffect == 0) FastLED.show();
  }
}