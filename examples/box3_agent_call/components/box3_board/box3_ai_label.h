/* The "AI" mark on the BOX-3's screen: during a call it says that the voice is an AI's. Built only with CONFIG_ONESAY_AI_VOICE_LABEL="on"
 * (README.md, "The AI mark"); without it the screen stays dark, as before. */
#pragma once

#include <stdbool.h>

/* Once per boot, before any call: starts the panel, clears it and draws the words once; the backlight stays off. i2c_bus: the board's
 * i2c_master_bus_handle_t, read only to tell the two panels apart. language: "zh", "en" or "ja"; anything else is Chinese.
 * False: the screen did not start, the reason is printed, and no call may begin. */
bool box3_ai_label_start(void *i2c_bus, const char *language);

/* One write to the backlight's pin each: nothing is sent to the panel in a call. show: false when the pin cannot be written. */
bool box3_ai_label_show(void);
void box3_ai_label_hide(void);
