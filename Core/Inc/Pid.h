#pragma once

class Pid
{
public:
    Pid(float kp, float ki, float kd, float outMin, float outMax);
    void reset();
    float update(float setpoint, float measurement, float dt);

private:
    float kp_, ki_, kd_;
    float outMin_, outMax_;
    float integral_;
    float filtered_;        // згладжена температура (для D)
    bool  first_;
};
