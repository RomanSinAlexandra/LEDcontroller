#include "effects.h"

extern CRGB leds[];
extern int soundLevel;
extern int currentR;
extern int currentG;
extern int currentB;

// ==========================================
// ЛОКАЛЬНЫЕ ФУНКЦИИ ЭФФЕКТОВ
// ==========================================

static void effect_Rainbow(uint32_t ms) {
    fill_rainbow(leds, NUM_LEDS, ms / 20, 7);
}

static void effect_Breathe(uint32_t ms, int id) {
    float val = (exp(sin(ms / 1000.0 * PI)) - 0.36787944) * 108.0;
    CRGB color;
    if (id == 2) color = CRGB::Red;
    else if (id == 3) color = CRGB::Green;
    else if (id == 4) color = CRGB::Blue;
    else if (id == 8) color = CRGB::White;
    else if (id == 9) color = CRGB::Yellow;
    else if (id == 10) color = CRGB::Cyan;
    else if (id == 11) color = CRGB::Purple;
    else color = CHSV(ms / 50, 255, 255);
    
    fill_solid(leds, NUM_LEDS, color);
    fadeToBlackBy(leds, NUM_LEDS, 255 - val);
}

static void effect_Strobe(uint32_t ms) {
    if ((ms / 100) % 2 == 0) fill_solid(leds, NUM_LEDS, CRGB::White);
    else fill_solid(leds, NUM_LEDS, CRGB::Black);
}

static void effect_SharpColor(uint32_t ms) {
    fill_solid(leds, NUM_LEDS, CHSV((ms / 500) % 255, 255, 255));
}

static void effect_Sparks() {
    if (random8() < 20) leds[random16(NUM_LEDS)] = CHSV(random8(), 255, 255);
    fadeToBlackBy(leds, NUM_LEDS, 10);
}

static void effect_RunningRainbow(uint32_t ms) {
    fill_rainbow(leds, NUM_LEDS, ms / 10, 5);
}

static void effect_SharpRainbow(uint32_t ms) {
    fill_rainbow(leds, NUM_LEDS, (ms / 500) * 20, 20);
}

static void effect_ExplosionCenter(uint32_t ms) {
    static int center = 0;
    static int radius = 0;
    static CRGB expColor;
    static uint32_t lastUpdate = 0;

    if (ms - lastUpdate > 30) {
        lastUpdate = ms;
        fadeToBlackBy(leds, NUM_LEDS, 50);

        if (radius == 0) {
            center = random16(NUM_LEDS);
            expColor = CHSV(random8(), 255, 255);
            leds[center] = CRGB::White;
            radius++;
        } else if (radius < 10) {
            if (center + radius < NUM_LEDS) leds[center + radius] = expColor;
            if (center - radius >= 0) leds[center - radius] = expColor;
            radius++;
        } else {
            if (random8() < 5) radius = 0;
        }
    }
}

static void effect_Gradient() {
    fill_gradient_RGB(leds, NUM_LEDS, CRGB::Red, CRGB::Blue);
}

static void effect_USAFlag() {
    for(int i = 0; i < NUM_LEDS; i++) {
        if (i % 3 == 0) leds[i] = CRGB::Red;
        else if (i % 3 == 1) leds[i] = CRGB::White;
        else leds[i] = CRGB::Blue;
    }
}

static void effect_Rocket(uint32_t ms) {
    static int phase = 0; 
    static float pos = 0;
    static float velocity = 0;
    static CRGB rocketColor;
    
    const int numSparks = 7;
    static float sparkPos[numSparks];
    static float sparkVel[numSparks];
    static uint32_t lastUpdate = 0;

    if (ms - lastUpdate > 25) {
        lastUpdate = ms;
        fadeToBlackBy(leds, NUM_LEDS, 60);

        if (phase == 0) { 
            if (pos == 0) {
                velocity = random(10, 16) / 10.0f;
                rocketColor = CHSV(random8(), 255, 255);
            }
            if ((int)pos < NUM_LEDS) leds[(int)pos] = CRGB::White;
            if ((int)pos - 1 >= 0) leds[(int)pos - 1] = rocketColor;

            pos += velocity;
            velocity -= 0.04f;

            if (velocity <= 0 || pos >= NUM_LEDS - 1) {
                phase = 1; 
                for (int i = 0; i < numSparks; i++) {
                    sparkPos[i] = pos;
                    sparkVel[i] = random(-12, 12) / 10.0f;
                }
            }
        } 
        else if (phase == 1) { 
            bool sparksAlive = false;
            for (int i = 0; i < numSparks; i++) {
                sparkPos[i] += sparkVel[i];
                sparkVel[i] -= 0.05f;
                if (sparkPos[i] >= 0 && sparkPos[i] < NUM_LEDS) {
                    leds[(int)sparkPos[i]] += rocketColor;
                    sparksAlive = true;
                }
            }
            if (!sparksAlive) phase = 2; 
        } 
        else if (phase == 2) { 
            if (random8() < 4) {
                phase = 0;
                pos = 0;
            }
        }
    }
}

// --- НОВЫЕ ЭФФЕКТЫ ---

static void effect_Matrix() {
    if(random8() < 40) leds[random16(NUM_LEDS)] = CRGB(0, 255, 0); // Спавн зеленых точек
    fadeToBlackBy(leds, NUM_LEDS, 40); // Затухание создает хвосты
}

static void effect_Fire() {
    static byte heat[NUM_LEDS];
    // Остывание
    for(int i = 0; i < NUM_LEDS; i++) {
        heat[i] = qsub8(heat[i], random8(0, ((55 * 10) / NUM_LEDS) + 2));
    }
    // Движение тепла вверх
    for(int k = NUM_LEDS - 1; k >= 2; k--) {
        heat[k] = (heat[k - 1] + heat[k - 2] + heat[k - 2]) / 3;
    }
    // Искры
    if(random8() < 120) {
        int y = random8(7);
        heat[y] = qadd8(heat[y], random8(160, 255));
    }
    // Отрисовка
    for(int j = 0; j < NUM_LEDS; j++) {
        leds[j] = HeatColor(heat[j]);
    }
}

static void effect_Scanner() {
    fadeToBlackBy(leds, NUM_LEDS, 50); // Размытый след
    int pos = beatsin16(25, 0, NUM_LEDS - 1);
    leds[pos] = CRGB(currentR, currentG, currentB); // Бегающая точка выбранного цвета
}

// Плавное мерцание (Ночное Небо)
static void effect_Twinkle() {
    static uint8_t starBrightness[NUM_LEDS];
    for (int i = 0; i < NUM_LEDS; i++) {
        if (random8() < 10) { 
            if (random8() > 128) {
                starBrightness[i] = qadd8(starBrightness[i], 5);
            } else {
                starBrightness[i] = qsub8(starBrightness[i], 5);
            }
        }
        leds[i] = CRGB(starBrightness[i], starBrightness[i], starBrightness[i]);
    }
}

static void effect_Twinkle_Color() {
    fadeToBlackBy(leds, NUM_LEDS, 5); // Очень легкое глобальное затухание для глубины
    
    // Добавляем случайные "искры" цвета неба
    if (random8() < 20) {
        int pos = random16(NUM_LEDS);
        // Цвет: смесь синего и фиолетового
        leds[pos] = CHSV(random8(160, 190), 255, 255); 
    }
}

static void effect_Meteor(uint32_t ms) {
    fadeToBlackBy(leds, NUM_LEDS, 64);
    int pos = (ms / 30) % NUM_LEDS;
    leds[pos] = CRGB(currentR, currentG, currentB);
}

static void effect_Police(uint32_t ms) {
    int cycle = (ms / 150) % 4; // Быстрое мигание
    fill_solid(leds, NUM_LEDS, CRGB::Black);
    if(cycle == 0 || cycle == 2) {
        for(int i=0; i<NUM_LEDS/2; i++) leds[i] = CRGB::Red;
    } else if (cycle == 3) {
        for(int i=NUM_LEDS/2; i<NUM_LEDS; i++) leds[i] = CRGB::Blue;
    }
}

void effectFireworks(int soundLevel) {
    static int pos = NUM_LEDS; // Начинаем с конца
    fadeToBlackBy(leds, NUM_LEDS, 40);

    // Если звук громкий, запускаем новую ракету
    if (soundLevel > 100 && pos >= NUM_LEDS) {
        pos = 0; 
    }

    if (pos < NUM_LEDS) {
        leds[pos] = CRGB::White; // "Ракета"
        pos++;
        
        // В конце ленты "взрыв"
        if (pos >= NUM_LEDS - 1) {
            fill_solid(leds, NUM_LEDS, CHSV(random8(), 255, 255));
        }
    }
}

void effectVisualizer(int soundLevel) {
    // 1. Плавное затухание для эффекта "хвостов" у визуализатора
    fadeToBlackBy(leds, NUM_LEDS, 50);

    // 2. Определяем, сколько светодиодов зажечь (усиливаем звук в 1.5 раза)
    int boostedSound = constrain(soundLevel * 1.5, 0, 255);
    int numLedsToLight = map(boostedSound, 0, 255, 0, NUM_LEDS);

    // 3. Рисуем визуализатор
    for (int i = 0; i < NUM_LEDS; i++) {
        if (i < numLedsToLight) {
            // Если светодиод еще не горит (черный), назначаем ему случайный цвет
            if (leds[i] == CRGB::Black) {
                leds[i] = CHSV(random8(), 255, 255);
            }
        } else {
            // Если звук упал, светодиоды выше уровня громкости гаснут
            leds[i] = CRGB::Black;
        }
    }
}

void effectSoundFire(int soundLevel) {
    fadeToBlackBy(leds, NUM_LEDS, 50); 
    int intensity = constrain(soundLevel * 2, 0, 255);
    int sparkCount = map(intensity, 0, 255, 1, 6);
    
    for (int i = 0; i < sparkCount; i++) {
        int pos = random(NUM_LEDS);
        uint8_t red = 255;
        uint8_t green = map(intensity, 0, 255, 50, 200); 
        uint8_t blue = map(intensity, 150, 255, 0, 255); 
        
        leds[pos] += CRGB(red, green, blue);
    }
}

void effectSound(int soundLevel) {
    static uint8_t hue = 0;
    static uint32_t lastUpdate = 0;

    soundLevel = constrain(soundLevel, 0, 255);
    uint8_t speed = map(soundLevel, 0, 255, 1, 15);

    if (millis() - lastUpdate > 20) {
        lastUpdate = millis();
        hue += speed;
    }

    uint8_t brightness = map(soundLevel, 0, 255, 50, 255);
    fill_solid(leds, NUM_LEDS, CHSV(hue, 255, brightness));
}

void effectMusicFlow(int soundLevel) {
    static uint8_t hue = 0;
    static uint8_t lastBrightness = 0;
    
    uint8_t targetBrightness = map(constrain(soundLevel, 0, 255), 0, 255, 30, 255);
    
    if (lastBrightness < targetBrightness) lastBrightness += 10;
    else if (lastBrightness > targetBrightness) lastBrightness -= 5;

    if (soundLevel > 120) { 
        hue += 15; 
    } else {
        hue += 1;  
    }
    
    fill_solid(leds, NUM_LEDS, CHSV(hue, 220, lastBrightness));
}

void effectRainbowSound(int soundLevel) {
    static uint8_t baseHue = 0;
    static uint32_t lastUpdate = 0;

    soundLevel = constrain(soundLevel, 0, 255);

    if (millis() - lastUpdate > 20) {
        lastUpdate = millis();
        baseHue += map(soundLevel, 0, 255, 1, 10);
    }

    uint8_t delta = map(soundLevel, 0, 255, 3, 25);
    fill_rainbow(leds, NUM_LEDS, baseHue, delta);
    FastLED.setBrightness(map(soundLevel, 0, 255, 60, 255));
}

void effectOshiNoKo_Sound(int soundLevel) {
    uint8_t breath = beatsin8(30, 50, 100); 
    fill_solid(leds, NUM_LEDS, CHSV(210, 200, breath)); 

    if (soundLevel > 100) {
        int pos = random16(NUM_LEDS);
        leds[pos] = CRGB::White;
        
        if (pos + 1 < NUM_LEDS) leds[pos + 1] = CRGB(255, 105, 180);
        if (pos - 1 >= 0) leds[pos - 1] = CRGB(255, 105, 180);
    }
}

void effectOshiNoKo_Idle() {
    fadeToBlackBy(leds, NUM_LEDS, 10);
    
    if (random8() < 40) {
        int pos = random16(NUM_LEDS);
        if (random8() > 128) {
            leds[pos] = CRGB(255, 105, 180); 
        } else {
            leds[pos] = CRGB(0, 255, 255);   
        }
    }
}

// ==========================================
// ГЛАВНЫЙ РОУТЕР ЭФФЕКТОВ
// ==========================================

void runEffect(int id) {
    uint32_t ms = millis();
    
    switch (id) {
        case 1: effect_Rainbow(ms); break;
        case 2: case 3: case 4: case 8: case 9: case 10: case 11: case 12: 
            effect_Breathe(ms, id); break;
        case 5: effect_Strobe(ms); break;
        case 6: effect_SharpColor(ms); break;
        case 7: effect_Sparks(); break;
        case 13: effect_RunningRainbow(ms); break;
        case 14: effect_SharpRainbow(ms); break;
        case 15: effect_ExplosionCenter(ms); break;
        case 16: effect_Gradient(); break;
        case 17: effect_USAFlag(); break;
        case 18: effect_Rocket(ms); break;
        
        // НОВЫЕ:
        case 19: effect_Matrix(); break;
        case 20: effect_Fire(); break;
        case 21: effect_Scanner(); break;
        case 22: effect_Twinkle(); break; // Теперь вызывает исправленное "Ночное небо"
        case 23: effect_Meteor(ms); break;
        case 24: effect_Police(ms); break;
        case 25: effectOshiNoKo_Idle(); break;
    }
    
    FastLED.show();
}

void runSoundEffect(int id, int level) {
    switch (id) {
        case 26: effectFireworks(level); break;
        case 27: effectVisualizer(level); break;
        case 28: effectSoundFire(level); break;
        case 29: effectSound(level); break;
        case 30: effectRainbowSound(level); break;
        case 31: effectMusicFlow(level); break;
        case 32: effectOshiNoKo_Sound(level); break;
    }
    FastLED.show(); 
}