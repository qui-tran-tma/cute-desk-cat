// What other modules (the setup web page) may do to the pet. Implemented in main.cpp.
#pragma once
#include "persona/persona.h"

namespace app {
void setMood(Mood m);
Mood mood();
void noteActivity();  // counts as a touch: resets the "go to sleep" timer
}  // namespace app
