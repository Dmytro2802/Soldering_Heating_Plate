#include "app.h"
#include "main.h"
#include "spi.h"
#include "tim.h"
#include "st7735.h"
#include "Max31855.h"
#include "Encoder.h"
#include "Button.h"
#include "Pid.h"
#include "Heater.h"
#include "Buzzer.h"
#include "Screen.h"
#include <stdio.h>
#include <stdlib.h>

static Max31855 thermocouple(&hspi2, TC_CS_GPIO_Port, TC_CS_Pin);
static Encoder encoder(&htim4);
static Button button(KEY_GPIO_Port, KEY_Pin);
static Pid pid(1.0f, 0.05f, 10.0f, 0.0f, 100.0f);   // Kp, Ki, Kd, мін %, макс %
static Heater heater(&htim2, TIM_CHANNEL_2);
static Buzzer buzzer(BUZZER_GPIO_Port, BUZZER_Pin);
static Screen screen;

static const int      SETPOINT_MIN        = 30;
static const int      SETPOINT_MAX        = 250;
static const int      SETPOINT_STEP       = 5;
static const float    MAX_TEMP_C          = 270.0f;   // аварійна межа перегріву
static const float    TARGET_BAND_C       = 2.0f;     // "досягли уставки" = в межах ±2 °C
static const uint32_t NO_HEAT_TIMEOUT_MS  = 60000;    // скільки чекаємо росту температури
static const float    NO_HEAT_MIN_RISE_C  = 5.0f;     // який ріст вважаємо "нагрів працює"
static const float    NO_HEAT_MIN_POWER   = 80.0f;    // перевірка діє, лише коли ПІД дає ≥80 %
static int setpoint = 100;

enum class State { Idle, Heating, Fault };
enum class Reason { None, Sensor, OverTemp, NoHeat };   // причина аварії

static State state = State::Idle;
static State lastState = State::Idle;               // для звуку при вході в аварію
static Reason reason = Reason::None;
static bool thermoOk = false;
static bool targetReached = false;                  // звук "досягли уставки" лише раз
static float power = 0.0f;                          // потужність нагріву, %

// для захисту "температура не росте"
static uint32_t progressTime = 0;                   // коли востаннє бачили прогрес
static float progressTemp = 0.0f;                   // температура в той момент

// Перемальовує екран за поточним станом (Screen сам малює лише зміни)
static void refreshScreen()
{
    if (state == State::Fault)
    {
        FaultKind kind = FaultKind::Sensor;
        if (reason == Reason::OverTemp) { kind = FaultKind::OverTemp; }
        if (reason == Reason::NoHeat)   { kind = FaultKind::NoHeat; }
        screen.showFault(kind);
        return;
    }

    static bool atTarget = false;                   // з гістерезисом, щоб колір не миготів
    MainMode mode = MainMode::Idle;
    if (state == State::Heating)
    {
        float diff = thermocouple.temperature() - (float)setpoint;
        if (diff < 0) { diff = -diff; }
        if (diff <= TARGET_BAND_C)          { atTarget = true; }
        else if (diff > 2.0f * TARGET_BAND_C) { atTarget = false; }
        mode = atTarget ? MainMode::AtTarget : MainMode::Heating;
    }
    else
    {
        atTarget = false;
    }
    screen.showMain(thermocouple.temperature(), setpoint, (int)(power + 0.5f), mode);
}

extern "C" void App_Init(void)
{
    encoder.begin();
    heater.off();
    buzzer.off();
    refreshScreen();
}

extern "C" void App_Loop(void)
{
    // 0. Зумер: вимикає звук, коли час вийшов
    buzzer.update();

    // 1. Енкодер: змінює уставку
    int clicks = encoder.readClicks();
    if (clicks != 0)
    {
        setpoint += clicks * SETPOINT_STEP;
        if (setpoint < SETPOINT_MIN) { setpoint = SETPOINT_MIN; }
        if (setpoint > SETPOINT_MAX) { setpoint = SETPOINT_MAX; }
        targetReached = false;            // нова уставка → знову сповістимо про досягнення
        refreshScreen();
        buzzer.beep(15);
    }

    // 2. Кнопка: переходи між станами
    Button::Event ev = button.update();
    bool belowLimit = (thermocouple.temperature() < MAX_TEMP_C);
    switch (state)
    {
    case State::Idle:
        if (ev == Button::LongPress && thermoOk)
        {
            pid.reset();
            targetReached = false;
            progressTime = HAL_GetTick();                    // стартуємо відлік "росту"
            progressTemp = thermocouple.temperature();
            state = State::Heating;
            refreshScreen();
            buzzer.beep(100);
        }
        break;

    case State::Heating:
        if (ev == Button::ShortPress || ev == Button::LongPress)   // зупинка: будь-яке натискання
        {
            state = State::Idle;
            power = 0.0f;
            heater.off();
            refreshScreen();
            buzzer.beep(100);
        }
        break;

    case State::Fault:
        if (ev == Button::LongPress && thermoOk && belowLimit)
        {
            reason = Reason::None;
            state = State::Idle;
            refreshScreen();
            buzzer.beep(100);
        }
        break;
    }

    // 3. Раз на 250 мс: термопара + захисти + ПІД + нагрівач
    static uint32_t lastTick = 0;
    uint32_t now = HAL_GetTick();
    if (now - lastTick >= 250)
    {
        float dt = (now - lastTick) / 1000.0f;
        lastTick = now;

        thermoOk = thermocouple.update();
        float temp = thermocouple.temperature();

        if (!thermoOk)
        {
            if (state != State::Fault) { reason = Reason::Sensor; }   // не затираємо першу причину
            state = State::Fault;
        }
        else if (state == State::Heating && temp > MAX_TEMP_C)
        {
            reason = Reason::OverTemp;
            state = State::Fault;
        }
        else if (state == State::Heating)
        {
            // захист "температура не росте": термопара відпала або нагрів не працює
            bool needsHeat = (temp < (float)setpoint - TARGET_BAND_C) && (power >= NO_HEAT_MIN_POWER);
            if (!needsHeat || (temp - progressTemp) >= NO_HEAT_MIN_RISE_C)
            {
                progressTime = now;       // прогрес є (або нагрівати не треба): перезапуск відліку
                progressTemp = temp;
            }
            else if (now - progressTime >= NO_HEAT_TIMEOUT_MS)
            {
                reason = Reason::NoHeat;
                state = State::Fault;
            }
        }

        if (state == State::Heating)
        {
            power = pid.update((float)setpoint, temp, dt);

            // досягли уставки (±2 °C): один довгий звук
            float diff = temp - (float)setpoint;
            if (diff < 0) { diff = -diff; }
            if (!targetReached && diff <= TARGET_BAND_C)
            {
                targetReached = true;
                buzzer.beep(300);
            }
        }
        else
        {
            power = 0.0f;                 // у IDLE і FAULT нагрів завжди нуль
        }

        heater.setPower(power);

        // вхід в аварію: один дуже довгий звук
        if (state == State::Fault && lastState != State::Fault)
        {
            buzzer.beep(1000);
        }
        lastState = state;

        refreshScreen();
    }
}
