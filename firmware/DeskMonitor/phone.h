#pragma once
#include "config.h"
#if PHONE_DISPLAY
#include "ui.h"
#include "input.h"
namespace phone {
bool begin(LGFX_Sprite& screen);
void poll(int page,int brightness,int& steps,input::Event& ev);
}
#endif
