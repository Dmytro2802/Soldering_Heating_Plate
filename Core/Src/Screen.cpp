#include "Screen.h"
#include "st7735.h"
#include <stdio.h>
#include <string.h>

static const uint16_t C_BG      = ST7735_BLACK;
static const uint16_t C_WHITE   = ST7735_WHITE;
static const uint16_t C_LIGHT   = ST7735_COLOR565(200, 200, 200);
static const uint16_t C_GRAY    = ST7735_COLOR565(128, 128, 128);
static const uint16_t C_ORANGE  = ST7735_COLOR565(255, 160, 32);
static const uint16_t C_BLUE    = ST7735_COLOR565(64, 190, 255);
static const uint16_t C_GREEN   = ST7735_COLOR565(60, 220, 90);
static const uint16_t C_FAULTBG = ST7735_COLOR565(110, 20, 25);
static const uint16_t C_PINK    = ST7735_COLOR565(240, 190, 190);

// Шкала смужки (термометр): від 0 до 250 °C (250 = максимальна уставка)
static const float BAR_MIN_C = 0.0f;
static const float BAR_MAX_C = 250.0f;

// Розмітка розрахована на висоту 128; якщо екран вищий, зсуваємо вміст до центру
static int yOffset()
{
    return (ST7735_HEIGHT > 128) ? (ST7735_HEIGHT - 128) / 2 : 0;
}

static int centerX(int textWidthPx)
{
    int x = (ST7735_WIDTH - textWidthPx) / 2;
    return (x < 0) ? 0 : x;
}

static void writeCentered(int y, const char* text, FontDef font, uint16_t color, uint16_t bg)
{
    ST7735_FillRectangle(0, y, ST7735_WIDTH, font.height, bg);
    ST7735_WriteString(centerX((int)(strlen(text) * font.width)), y, text, font, color, bg);
}

// Символ шрифту, збільшений у scale разів (малюємо тільки "увімкнені" пікселі)
static void drawGlyph(int x, int y, char ch, FontDef font, int scale, uint16_t color)
{
    if (ch < 32 || ch > 126) { return; }
    for (int row = 0; row < font.height; row++)
    {
        uint16_t bits = font.data[(ch - 32) * font.height + row];
        int col = 0;
        while (col < font.width)
        {
            if ((bits << col) & 0x8000)
            {
                int start = col;
                while (col < font.width && ((bits << col) & 0x8000)) { col++; }
                ST7735_FillRectangle(x + start * scale, y + row * scale,
                                     (col - start) * scale, scale, color);
            }
            else
            {
                col++;
            }
        }
    }
}

static int roundTemp(float t)
{
    int v = (int)(t + (t >= 0.0f ? 0.5f : -0.5f));
    if (v > 999) { v = 999; }
    if (v < -99) { v = -99; }
    return v;
}

// Положення на шкалі смужки: 0.0 (ліво) ... 1.0 (право)
static float barFraction(float tempC)
{
    float f = (tempC - BAR_MIN_C) / (BAR_MAX_C - BAR_MIN_C);
    if (f < 0.0f) { f = 0.0f; }
    if (f > 1.0f) { f = 1.0f; }
    return f;
}

static uint16_t modeColor(MainMode mode)
{
    switch (mode)
    {
    case MainMode::Heating:  return C_ORANGE;
    case MainMode::AtTarget: return C_GREEN;
    default:                 return C_LIGHT;
    }
}

void Screen::drawTemperature(int t, uint16_t color)
{
    char s[8];
    snprintf(s, sizeof(s), "%d", t);
    int len = (int)strlen(s);

    const int scale = 2;
    const int cw = Font_16x26.width * scale;          // ширина однієї великої цифри
    const int ch = Font_16x26.height * scale;
    int groupW = len * cw + 4 + 12;                   // цифри + проміжок + значок градуса
    int x = centerX(groupW);
    int y = yOffset() + 6;

    ST7735_FillRectangle(0, y, ST7735_WIDTH, ch, C_BG);
    for (int i = 0; i < len; i++)
    {
        drawGlyph(x + i * cw, y, s[i], Font_16x26, scale, color);
    }
    int rx = x + len * cw + 4;                        // значок градуса: маленьке кільце
    ST7735_FillRectangle(rx, y, 12, 12, color);
    ST7735_FillRectangle(rx + 3, y + 3, 6, 6, C_BG);
}

void Screen::drawTarget(int setpoint)
{
    char s[16];
    snprintf(s, sizeof(s), "SET %dC", setpoint);
    writeCentered(yOffset() + 64, s, Font_11x18, C_BLUE, C_BG);
}

// Смужка-термометр: заповнення = поточна температура, синя риска = уставка
void Screen::drawBar(float temp, int setpoint, uint16_t color, bool full)
{
    const int x = 8;
    const int w = ST7735_WIDTH - 16;
    const int y = yOffset() + 90;
    const int innerW = w - 2;

    int fill = (int)(barFraction(temp) * innerW);
    int mark = x + 1 + (int)(barFraction((float)setpoint) * (innerW - 2));

    if (!full && fill == lastFill_ && mark == lastMark_) { return; }   // нічого не змінилось

    ST7735_FillRectangle(x, y - 4, w, 16, C_BG);              // стираємо смужку разом зі старою рискою
    ST7735_FillRectangle(x, y, w, 8, C_GRAY);                 // рамка
    ST7735_FillRectangle(x + 1, y + 1, innerW, 6, C_BG);      // порожня середина
    if (fill > 0)
    {
        ST7735_FillRectangle(x + 1, y + 1, fill, 6, color);   // заповнення = температура
    }
    ST7735_FillRectangle(mark, y - 4, 2, 16, C_BLUE);         // риска = уставка

    lastFill_ = fill;
    lastMark_ = mark;
}

void Screen::drawState(MainMode mode, int power, uint16_t color)
{
    char s[16];
    uint16_t textColor = color;
    switch (mode)
    {
    case MainMode::Heating:
        snprintf(s, sizeof(s), "HEAT %d%%", power);
        break;
    case MainMode::AtTarget:
        snprintf(s, sizeof(s), "HOLD %d%%", power);
        break;
    default:
        snprintf(s, sizeof(s), "HEAT OFF");
        textColor = C_GRAY;
        break;
    }
    writeCentered(yOffset() + 106, s, Font_11x18, textColor, C_BG);
}

void Screen::showMain(float temp, int setpoint, int power, MainMode mode)
{
    bool fresh = (page_ != Page::Main);
    if (fresh)
    {
        ST7735_FillScreen(C_BG);
        page_ = Page::Main;
    }
    bool modeChanged = fresh || (mode != lastMode_);
    uint16_t color = modeColor(mode);

    int t = roundTemp(temp);
    float shift = temp - (float)lastTemp_;
    if (shift < 0) { shift = -shift; }
    if (modeChanged || (t != lastTemp_ && shift >= 0.8f))   // гістерезис: шум ±0.25 не викликає перемальовування
    {
        drawTemperature(t, color);
        lastTemp_ = t;
    }
    if (modeChanged || setpoint != lastSetpoint_)
    {
        drawTarget(setpoint);
        lastSetpoint_ = setpoint;
    }
    drawBar(temp, setpoint, color, modeChanged);
    if (modeChanged || power != lastPower_)
    {
        drawState(mode, power, color);
        lastPower_ = power;
    }
    lastMode_ = mode;
}

void Screen::showFault(FaultKind kind)
{
    if (page_ == Page::Fault && kind == lastFault_) { return; }   // вже намальовано
    page_ = Page::Fault;
    lastFault_ = kind;

    const int oy = yOffset();
    ST7735_FillScreen(C_FAULTBG);
    writeCentered(oy + 10, "!! FAULT !!", Font_11x18, C_WHITE, C_FAULTBG);

    const int dw = 24, dh = 6, gap = 16;              // три риски "- - -" замість температури
    int x0 = centerX(3 * dw + 2 * gap);
    for (int i = 0; i < 3; i++)
    {
        ST7735_FillRectangle(x0 + i * (dw + gap), oy + 44, dw, dh, C_WHITE);
    }

    const char* text = "SENSOR FAIL";
    if (kind == FaultKind::OverTemp) { text = "OVERTEMP"; }
    if (kind == FaultKind::NoHeat)   { text = "NO HEAT"; }
    writeCentered(oy + 66, text, Font_11x18, C_PINK, C_FAULTBG);

    writeCentered(oy + 96, "Heater OFF", Font_7x10, C_PINK, C_FAULTBG);
    writeCentered(oy + 110, "KEY 2s: reset", Font_7x10, C_PINK, C_FAULTBG);
}
