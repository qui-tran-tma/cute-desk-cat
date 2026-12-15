// What other modules (the setup web page) may do to the cat. Implemented in main.cpp.
#pragma once
#include "face.h"

namespace app {
void setMood(Mood m);
Mood mood();
void noteActivity();  // counts as a touch: resets the "go to sleep" timer
}  // namespace app
