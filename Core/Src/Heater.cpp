#include "Heater.h"

Heater::Heater(TIM_HandleTypeDef* tim, uint32_t channel) : tim_(tim), channel_(channel)
{
}

void Heater::setPower(float percent)
{
    if (percent < 0.0f)   { percent = 0.0f; }
    if (percent > 100.0f) { percent = 100.0f; }

    uint32_t period = __HAL_TIM_GET_AUTORELOAD(tim_) + 1;      // у нас 10000 кроків = 1 с
    uint32_t compare = (uint32_t)(percent * period / 100.0f);
    __HAL_TIM_SET_COMPARE(tim_, channel_, compare);
}

void Heater::off()
{
    __HAL_TIM_SET_COMPARE(tim_, channel_, 0);
}
