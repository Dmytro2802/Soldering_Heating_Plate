#include "Max31855.h"

Max31855::Max31855(SPI_HandleTypeDef* spi, GPIO_TypeDef* csPort, uint16_t csPin)
    : spi_(spi), csPort_(csPort), csPin_(csPin)
{
}

bool Max31855::update()
{
    uint8_t buf[4];

    HAL_GPIO_WritePin(csPort_, csPin_, GPIO_PIN_RESET);
    HAL_StatusTypeDef status = HAL_SPI_Receive(spi_, buf, 4, 100);
    HAL_GPIO_WritePin(csPort_, csPin_, GPIO_PIN_SET);

    if (status != HAL_OK)
    {
        return false;
    }

    uint32_t raw = ((uint32_t)buf[0] << 24) | ((uint32_t)buf[1] << 16) |
                   ((uint32_t)buf[2] << 8)  |  (uint32_t)buf[3];

    fault_ = (uint8_t)(raw & 0x07);
    internal_ = (float)(((int32_t)(raw << 16)) >> 20) * 0.0625f;

    if (raw & (1UL << 16))
    {
        return false;                    // помилка: температуру не оновлюємо
    }

    tc_ = (float)(((int32_t)raw) >> 18) * 0.25f;
    return true;
}
