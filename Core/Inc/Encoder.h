#ifndef ENCODER_H
#define ENCODER_H

#include "main.h"

class Encoder
{
public:
    explicit Encoder(TIM_HandleTypeDef* tim);

    void begin();          // запам'ятати поточне положення
    int readClicks();      // скільки кліків з минулого виклику (вправо +, вліво -)

private:
    TIM_HandleTypeDef* tim_;
    int16_t lastRaw_ = 0;
};

#endif /* ENCODER_H */
