#ifndef HEATER_H
#define HEATER_H

#include "main.h"

class Heater
{
public:
    Heater(TIM_HandleTypeDef* tim, uint32_t channel);

    void setPower(float percent);   // 0..100 %
    void off();

private:
    TIM_HandleTypeDef* tim_;
    uint32_t channel_;
};

#endif /* HEATER_H */
