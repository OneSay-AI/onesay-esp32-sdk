# Build metadata for the audio build.
# No managed source is rewritten; Task native adaptations remain private.
function(onesay_rtc_idf_compat)
  # IDF 6 split these dependencies out of the former umbrella driver component.
  idf_component_get_property(onesay_codec_lib espressif__esp_codec_dev COMPONENT_LIB)
  foreach(onesay_driver esp_driver_gpio esp_driver_i2c esp_driver_spi esp_driver_i2s)
    idf_component_get_property(onesay_driver_lib "${onesay_driver}" COMPONENT_LIB)
    target_link_libraries("${onesay_codec_lib}" PRIVATE "${onesay_driver_lib}")
  endforeach()
  # esp_codec_dev 1.4.0 relies on an incidental include for ESP_IDF_VERSION_VAL.
  idf_component_get_property(onesay_codec_dir espressif__esp_codec_dev COMPONENT_DIR)
  set_property(SOURCE "${onesay_codec_dir}/platform/audio_codec_ctrl_spi.c"
    TARGET_DIRECTORY "${onesay_codec_lib}" APPEND PROPERTY COMPILE_OPTIONS
    "-include" "esp_idf_version.h")

  # Official media_lib_utils 0.9.0 owns data_queue/msg_q after the SAL split.
  idf_component_get_property(onesay_av_render_lib tempotian__av_render COMPONENT_LIB)
  idf_component_get_property(onesay_media_utils_lib tempotian__media_lib_utils COMPONENT_LIB)
  target_link_libraries("${onesay_av_render_lib}" PRIVATE "${onesay_media_utils_lib}")

  # esp-dsp 1.6.0 relied on transitive standard headers removed by GCC 15.
  idf_component_get_property(onesay_dsp_lib espressif__esp-dsp COMPONENT_LIB)
  idf_component_get_property(onesay_dsp_dir espressif__esp-dsp COMPONENT_DIR)
  foreach(onesay_dsp_tu modules/kalman/ekf/common/ekf.cpp modules/kalman/ekf_imu13states/ekf_imu13states.cpp)
    set_property(SOURCE "${onesay_dsp_dir}/${onesay_dsp_tu}" TARGET_DIRECTORY "${onesay_dsp_lib}"
      APPEND PROPERTY COMPILE_OPTIONS "-include" "cmath")
  endforeach()
endfunction()
