// DCSS-Korean: iPhone/iPad support (built only with -DDCSS_IOS).
#pragma once

#ifdef DCSS_IOS
struct SDL_Window;

// Smaller side of the screen in points; picks the Android-style layout.
int ios_ref_display_size();
// 0 hide, 1 show, 2 toggle the on-screen keyboard.
bool ios_keyboard_control(int action);
// Turn text input on and add the Esc/Tab/Ctrl bar above the keyboard.
void ios_setup_keyboard(SDL_Window *window);
#endif
