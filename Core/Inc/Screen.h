#pragma once
#include <stdint.h>

enum class MainMode  { Idle, Heating, AtTarget };
enum class FaultKind { Sensor, OverTemp, NoHeat };

class Screen
{
public:
    // Головний екран: малює лише те, що змінилося
    void showMain(float temp, int setpoint, int powerPercent, MainMode mode);
    // Екран аварії (на весь екран)
    void showFault(FaultKind kind);

private:
    enum class Page { None, Main, Fault };

    void drawTemperature(int t, uint16_t color);
    void drawTarget(int setpoint);
    void drawBar(float temp, int setpoint, uint16_t color, bool full);
    void drawState(MainMode mode, int power, uint16_t color);

    Page page_ = Page::None;
    MainMode lastMode_ = MainMode::Idle;
    FaultKind lastFault_ = FaultKind::Sensor;
    int lastTemp_ = 0;
    int lastSetpoint_ = 0;
    int lastPower_ = 0;
    int lastFill_ = 0;
    int lastMark_ = 0;
};
