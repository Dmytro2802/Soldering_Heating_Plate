#ifndef BUTTON_H
#define BUTTON_H

#include "main.h"

class Button
{
public:
    enum Event { None, ShortPress, LongPress };

    Button(GPIO_TypeDef* port, uint16_t pin);
    Event update();      // викликати якомога частіше

private:
    GPIO_TypeDef* port_;
    uint16_t pin_;
    bool pressed_ = false;
    bool longFired_ = false;
    uint32_t pressedAt_ = 0;
};

#endif /* BUTTON_H */
