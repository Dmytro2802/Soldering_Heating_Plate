#include "Encoder.h"

Encoder::Encoder(TIM_HandleTypeDef* tim) : tim_(tim)
{
}

void Encoder::begin()
{
    lastRaw_ = (int16_t)__HAL_TIM_GET_COUNTER(tim_);
}

int Encoder::readClicks()
{
    int16_t now = (int16_t)__HAL_TIM_GET_COUNTER(tim_);
    int16_t diff = (int16_t)(now - lastRaw_);
    int clicks = diff / 4;                       // 4 відліки = 1 клік

    lastRaw_ = (int16_t)(lastRaw_ + clicks * 4); // залишок менше кліка лишається на потім
    return clicks;
}
