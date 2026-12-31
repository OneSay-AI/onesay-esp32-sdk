# The strong onesay_agent_call_configure with the BOX-3 media port. Code only: every value it loads lives in the board's NVS partition.
# WHOLE_ARCHIVE links the strong hook over the example's weak default.
# esp_capture (its AEC source, as LiveKit's minimal) and esp-sr (its voice detector) are private dependencies in idf_component.yml,
# declared with the RTC settings; the component manager adds them to this component's requirements.
set(box3_board_srcs "box3_board.c")
# The AI mark on the screen (README.md): "on" or "off"; not set builds without it.
if(CONFIG_ONESAY_AI_VOICE_LABEL STREQUAL "on")
  list(APPEND box3_board_srcs "box3_ai_label.c")
elseif(NOT "${CONFIG_ONESAY_AI_VOICE_LABEL}" MATCHES "^(off)?$")
  message(FATAL_ERROR "CONFIG_ONESAY_AI_VOICE_LABEL is \"${CONFIG_ONESAY_AI_VOICE_LABEL}\": write \"on\" or \"off\"")
endif()
idf_component_register(SRCS ${box3_board_srcs}
                       PRIV_INCLUDE_DIRS "${PROJECT_DIR}/main"
                       REQUIRES onesay
                       PRIV_REQUIRES codec_board esp_codec_dev nvs_flash esp_timer esp_wifi esp_netif esp_event mbedtls esp_hw_support esp_driver_usb_serial_jtag esp_driver_gpio esp_driver_i2c esp_driver_spi esp_lcd
                       WHOLE_ARCHIVE)
if(CONFIG_ONESAY_AI_VOICE_LABEL STREQUAL "on")
  target_compile_definitions(${COMPONENT_LIB} PRIVATE BOX3_AI_LABEL=1)
elseif("${CONFIG_ONESAY_AI_VOICE_LABEL}" STREQUAL "")
  message(WARNING "CONFIG_ONESAY_AI_VOICE_LABEL is not set: the screen shows no AI mark. Set it to \"on\" or \"off\" (README.md)")
  target_compile_definitions(${COMPONENT_LIB} PRIVATE BOX3_AI_LABEL_NOT_SET=1)
endif()
# The level line's view of the raw slots (box3_board.c): a link-time wrapper of esp_codec_dev_read, which esp_capture's AEC source calls.
target_link_options(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=esp_codec_dev_read")
# Only with CONFIG_BOX3_BOARD_DIAGNOSTICS: the media-count wrappers in box3_board.c. The component is WHOLE_ARCHIVE, so their object is always linked.
if(CONFIG_BOX3_BOARD_DIAGNOSTICS)
  target_link_options(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=esp_peer_send_audio" "-Wl,--wrap=av_render_add_audio_data" "-Wl,--wrap=esp_peer_open")
endif()
