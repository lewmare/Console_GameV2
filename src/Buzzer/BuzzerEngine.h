#ifndef BUZZER_ENGINE_H
#define BUZZER_ENGINE_H

#include <Arduino.h>

// ==================== BUZZER ENGINE ====================
enum BuzzerState
{
    BUZZER_IDLE,
    BUZZER_PLAYING,
    BUZZER_WAITING
};

struct BuzzerEngine
{
    int pin;
    int Buzzer_Channel;
    int volume;
    const int *melody;
    const int *duration;
    int length, currentNote, cachedVolume;
    int singleMelody[1], singleDuration[1];
    unsigned long lastTime;
    BuzzerState state;
    bool buzzerEnabled = true;

    void init(int p, int v, int s);
    void play(const int *m, const int *d, int len);
    void update();
    void playOnceTone(int freq, int dur);
    bool isPlaying();
    void setVolume(int v);
};

inline void BuzzerEngine::playOnceTone(int freq, int dur)
{
    singleMelody[0] = freq;
    singleDuration[0] = dur;
    play(singleMelody, singleDuration, 1);
}
inline void BuzzerEngine::init(int p, int v, int s)
{
    pin = p;
    state = BUZZER_IDLE;
    Buzzer_Channel = s;
    volume = v;

    // Configure PWM for buzzer
    pinMode(pin, OUTPUT);
    ledcSetup(Buzzer_Channel, 2000, 8);
    ledcAttachPin(pin, Buzzer_Channel);
}

inline void BuzzerEngine::play(const int *m, const int *d, int len)
{

    if (!buzzerEnabled)
    {
        return;
    }

    melody = m;
    duration = d;
    length = len;
    currentNote = 0;
    state = BUZZER_PLAYING;
    lastTime = millis();
    int volumePercent = volume;
    cachedVolume = map(volumePercent, 0, 100, 0, 255);
    if (cachedVolume == 0)
    {
        state = BUZZER_IDLE;
        return;
    }
    ledcWriteTone(Buzzer_Channel, melody[currentNote]);
    ledcWrite(Buzzer_Channel, cachedVolume);
}

inline void BuzzerEngine::update()
{
    if (state == BUZZER_IDLE)
        return;
    unsigned long now = millis();
    if (state == BUZZER_PLAYING)
    {
        if (now - lastTime >= (unsigned long)duration[currentNote])
        {
            ledcWriteTone(Buzzer_Channel, 0);
            lastTime = now;
            state = BUZZER_WAITING;
        }
    }
    else if (state == BUZZER_WAITING)
    {
        if (now - lastTime >= 20)
        {
            currentNote++;
            if (currentNote >= length)
            {
                ledcWriteTone(Buzzer_Channel, 0);
                state = BUZZER_IDLE;
            }
            else
            {
                if (melody[currentNote] != 0)
                {
                    ledcWriteTone(Buzzer_Channel, melody[currentNote]);
                    ledcWrite(Buzzer_Channel, cachedVolume);
                }
                lastTime = now;
                state = BUZZER_PLAYING;
            }
        }
    }
}
inline bool BuzzerEngine::isPlaying()
{
    return state != BUZZER_IDLE;
}

inline void BuzzerEngine::setVolume(int v)
{
    volume = constrain(v, 0, 100);
    cachedVolume = map(volume, 0, 100, 0, 255);
    if (state == BUZZER_IDLE)
    {
        return;
    }
    if (cachedVolume == 0)
    {
        ledcWriteTone(Buzzer_Channel, 0);
        state = BUZZER_IDLE;
        return;
    }
    ledcWrite(Buzzer_Channel, cachedVolume);
}

#endif