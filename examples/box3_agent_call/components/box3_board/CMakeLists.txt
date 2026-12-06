# The strong onesay_agent_call_configure with the BOX-3 media port. Code only: every value it loads lives in the board's NVS partition.
# WHOLE_ARCHIVE links the strong hook over the example's weak default.
# esp_capture (its AEC source, as LiveKit's minimal) and esp-sr (its voice detector) are private dependencies in idf_component.yml,
# declared with the RTC settings; the component manager adds them to this component's requirements.
set(box3_board_srcs "box3_board.c")
idf_component_register(SRCS ${box3_board_srcs}
                       PRIV_INCLUDE_DIRS "${PROJECT_DIR}/main"
                       REQUIRES onesay
                       PRIV_REQUIRES codec_board esp_codec_dev nvs_flash esp_timer esp_wifi esp_netif esp_event mbedtls esp_hw_support esp_driver_usb_serial_jtag esp_driver_gpio
                       WHOLE_ARCHIVE)
# The level line's view of the raw slots (box3_board.c): a link-time wrapper of esp_codec_dev_read, which esp_capture's AEC source calls.
target_link_options(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=esp_codec_dev_read")
# Only with CONFIG_BOX3_BOARD_DIAGNOSTICS: the media-count wrappers in box3_board.c. The component is WHOLE_ARCHIVE, so their object is always linked.
if(CONFIG_BOX3_BOARD_DIAGNOSTICS)
  target_link_options(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=esp_peer_send_audio" "-Wl,--wrap=av_render_add_audio_data" "-Wl,--wrap=esp_peer_open")
endif()
