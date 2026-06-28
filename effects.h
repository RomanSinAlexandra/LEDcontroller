#ifndef EFFECTS_H
#define EFFECTS_H

#include <FastLED.h>

// Конфигурация ленты (перенесена сюда для глобального доступа)
#define NUM_LEDS 30 // <-- Укажите ваше количество светодиодов здесь

// Экспортируем переменные из основного файла, чтобы эффекты могли их читать
extern CRGB leds[NUM_LEDS];
extern int currentR;
extern int currentG;
extern int currentB;

// Главная функция вызова эффектов
void runSoundEffect(int id, int level);
void runEffect(int id);
void effectMusicFlow(int soundLevel);
void effectOshiNoKo_Idle();
void effectOshiNoKo_Sound(int soundLevel);

#endif