#pragma once
#include <stdint.h>

enum class ThrottleChannel : uint8_t { Left=0, Right=1, Brush=2 };
bool initializeThrottleDac();
bool throttleDacReady();
bool writeThrottleDac(ThrottleChannel channel, uint16_t millivolts);
