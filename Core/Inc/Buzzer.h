#pragma once
#include "main.h"

class Buzzer
{
public:
    Buzzer(GPIO_TypeDef* port, uint16_t pin);
    void off();
    void beep(uint32_t ms);   // пискнути ms мілісекунд (не блокує)
    void update();            // викликати в кожному циклі

private:
    GPIO_TypeDef* port_;
    uint16_t pin_;
    bool on_;
    uint32_t endTime_;
};
