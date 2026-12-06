idf_component_register(
  SRCS "app_main.c" "rtc_smoke.c" "voice_button.c"
  INCLUDE_DIRS "."
  PRIV_REQUIRES onesay
)
# voice_button.c/.h come from examples/voice_button, unchanged. The
# smoke drives its callable Task entrypoints; its demonstration app_main is
# renamed for this application only, so app_main.c stays the single entry.
set_source_files_properties("voice_button.c" PROPERTIES
  COMPILE_DEFINITIONS "app_main=onesay_voice_button_reused_demo_main")
