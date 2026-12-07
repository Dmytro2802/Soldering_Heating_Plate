#include "Pid.h"

// Згладжування температури для D: 0..1, менше = більше згладжування
static const float D_FILTER = 0.2f;

// Інтеграл працює, лише коли |помилка| менша за це значення (°C).
// Далеко від уставки він "заморожений", щоб не накопичувати борг під час розгону.
static const float I_ZONE = 20.0f;

static float clampf(float v, float lo, float hi) {
	if (v < lo) {
		return lo;
	}
	if (v > hi) {
		return hi;
	}
	return v;
}

Pid::Pid(float kp, float ki, float kd, float outMin, float outMax) :
		kp_(kp), ki_(ki), kd_(kd), outMin_(outMin), outMax_(outMax), integral_(
				0.0f), filtered_(0.0f), first_(true) {
}

void Pid::reset() {
	integral_ = 0.0f;
	first_ = true;
}

float Pid::update(float setpoint, float measurement, float dt) {
	if (dt <= 0.0f) {
		dt = 0.001f;
	}

	if (first_) {
		filtered_ = measurement;
		first_ = false;
	}
	float previous = filtered_;
	filtered_ += D_FILTER * (measurement - filtered_);
	float rate = (filtered_ - previous) / dt; // швидкість зміни температури, °C/с

	float error = setpoint - measurement;
	float absError = (error < 0.0f) ? -error : error;
	if (error < -I_ZONE) {
		integral_ = 0.0f;
	}
	float p = kp_ * error;
	float d = -kd_ * rate;  // D по вимірюванню: росте швидко → менше потужності

	float unsat = p + integral_ + d;
	float out = clampf(unsat, outMin_, outMax_);

	// інтеграл росте, лише поблизу уставки і якщо вихід не в насиченні
	// (або помилка виводить його з насичення)
	bool notSaturated = (unsat == out) || (unsat > outMax_ && error < 0.0f)
			|| (unsat < outMin_ && error > 0.0f);
	if (absError < I_ZONE && notSaturated) {
		integral_ += ki_ * error * dt;
		integral_ = clampf(integral_, outMin_, outMax_);
	}

	return clampf(p + integral_ + d, outMin_, outMax_);
}
