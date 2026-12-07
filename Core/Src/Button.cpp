#include "Button.h"

static const uint32_t DEBOUNCE_MS  = 30;
static const uint32_t LONG_PRESS_MS = 2000;

Button::Button(GPIO_TypeDef* port, uint16_t pin) : port_(port), pin_(pin)
{
}

Button::Event Button::update()
{
    bool down = (HAL_GPIO_ReadPin(port_, pin_) == GPIO_PIN_RESET);   // натиснуто = низький рівень
    uint32_t now = HAL_GetTick();

    if (down && !pressed_)
    {
        pressed_ = true;
        longFired_ = false;
        pressedAt_ = now;
        return None;
    }

    if (down && pressed_)
    {
        if (!longFired_ && (now - pressedAt_ >= LONG_PRESS_MS))
        {
            longFired_ = true;
            return LongPress;
        }
        return None;
    }

    if (!down && pressed_)
    {
        pressed_ = false;
        if (!longFired_ && (now - pressedAt_ >= DEBOUNCE_MS))
        {
            return ShortPress;
        }
        return None;
    }

    return None;
}
