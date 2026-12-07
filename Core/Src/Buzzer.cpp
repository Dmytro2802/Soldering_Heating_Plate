#include "Buzzer.h"

Buzzer::Buzzer(GPIO_TypeDef* port, uint16_t pin)
    : port_(port), pin_(pin), on_(false), endTime_(0)
{
}

void Buzzer::off()
{
    HAL_GPIO_WritePin(port_, pin_, GPIO_PIN_RESET);
    on_ = false;
}

void Buzzer::beep(uint32_t ms)
{
    uint32_t newEnd = HAL_GetTick() + ms;
    // якщо вже пищить, не вкорочуємо поточний звук
    if (!on_ || (int32_t)(newEnd - endTime_) > 0)
    {
        endTime_ = newEnd;
    }
    on_ = true;
    HAL_GPIO_WritePin(port_, pin_, GPIO_PIN_SET);   // PB2 = 1 → BC547 відкрито → зумер грає
}

void Buzzer::update()
{
    if (on_ && (int32_t)(HAL_GetTick() - endTime_) >= 0)
    {
        off();
    }
}
