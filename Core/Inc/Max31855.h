#ifndef MAX31855_H
#define MAX31855_H

#include "main.h"

class Max31855
{
public:
    Max31855(SPI_HandleTypeDef* spi, GPIO_TypeDef* csPort, uint16_t csPin);

    bool update();                       // true, якщо читання успішне
    float temperature() const { return tc_; }
    float internalTemperature() const { return internal_; }
    uint8_t fault() const { return fault_; }

private:
    SPI_HandleTypeDef* spi_;
    GPIO_TypeDef* csPort_;
    uint16_t csPin_;
    float tc_ = 0.0f;
    float internal_ = 0.0f;
    uint8_t fault_ = 0;
};

#endif /* MAX31855_H */
