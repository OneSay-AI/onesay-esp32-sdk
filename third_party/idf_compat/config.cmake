include("${CMAKE_CURRENT_LIST_DIR}/components.cmake")

# Validate the resolved Kconfig values, not just requested defaults. 
# They do not establish how an adapter or RTC behaves.
function(onesay_validate_rtc_build_config)
  foreach(onesay_required
      ONESAY_RTC_ENABLED ESP_CAPTURE_ENABLE_AUDIO
      MEDIA_LIB_CRYPT_ENABLE MEDIA_LIB_SOCKET_ENABLE MEDIA_LIB_TLS_ENABLE MEDIA_LIB_NETIF_ENABLE
      MBEDTLS_HAVE_TIME MBEDTLS_HAVE_TIME_DATE MBEDTLS_SSL_PROTO_TLS1_2
      MBEDTLS_SSL_PROTO_DTLS MBEDTLS_SSL_DTLS_SRTP MBEDTLS_X509_CREATE_C MBEDTLS_X509_CRT_PARSE_C)
    if(NOT CONFIG_${onesay_required})
      message(FATAL_ERROR "OneSay RTC requires CONFIG_${onesay_required}=y; load the component's sdkconfig.rtc.defaults")
    endif()
  endforeach()
  # LiveKit examples/minimal's settings: the WebSocket client and the timer stack always; the PSRAM allocation only where PSRAM is used
  # by malloc (a board without PSRAM is not refused). The SDK ships the example's values as defaults; a firmware may tune them, so only the
  # timer stack's minimum and the presence of the PSRAM allocation settings are required. The CPU clock is your firmware's.
  foreach(onesay_required ESP_WS_CLIENT_ENABLE_DYNAMIC_BUFFER ESP_WS_CLIENT_SEPARATE_TX_LOCK)
    if(NOT CONFIG_${onesay_required})
      message(FATAL_ERROR "OneSay RTC requires CONFIG_${onesay_required}=y (LiveKit examples/minimal); load the component's sdkconfig.rtc.defaults")
    endif()
  endforeach()
  if(NOT CONFIG_FREERTOS_TIMER_TASK_STACK_DEPTH OR CONFIG_FREERTOS_TIMER_TASK_STACK_DEPTH LESS 4096)
    message(FATAL_ERROR "OneSay RTC requires CONFIG_FREERTOS_TIMER_TASK_STACK_DEPTH >= 4096 (LiveKit examples/minimal); load the component's sdkconfig.rtc.defaults")
  endif()
  if(CONFIG_SPIRAM_USE_MALLOC)
    if(NOT CONFIG_MBEDTLS_EXTERNAL_MEM_ALLOC OR NOT CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP OR
        NOT DEFINED CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL OR NOT DEFINED CONFIG_SPIRAM_MALLOC_RESERVE_INTERNAL)
      message(FATAL_ERROR "OneSay RTC with PSRAM malloc requires LiveKit examples/minimal's allocation: CONFIG_MBEDTLS_EXTERNAL_MEM_ALLOC=y, "
        "CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP=y, CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL and CONFIG_SPIRAM_MALLOC_RESERVE_INTERNAL set (defaults 256 and 8192); load the component's sdkconfig.rtc.defaults")
    endif()
  endif()
  foreach(onesay_forbidden ESP_TLS_INSECURE ESP_TLS_SKIP_SERVER_CERT_VERIFY)
    if(CONFIG_${onesay_forbidden})
      message(FATAL_ERROR "OneSay RTC forbids CONFIG_${onesay_forbidden}")
    endif()
  endforeach()
  foreach(onesay_unsupported ESP_CAPTURE_ENABLE_VIDEO ESP_VIDEO_ENABLE_DVP_VIDEO_DEVICE CAM_CTRL_SPI_ENABLE
      MBEDTLS_SSL_PROTO_TLS1_3 ESP_TLS_CLIENT_SESSION_TICKETS)
    if(CONFIG_${onesay_unsupported})
      message(FATAL_ERROR "OneSay RTC audio does not support CONFIG_${onesay_unsupported}")
    endif()
  endforeach()
  # The resolved component versions are the ones OneSay built RTC with (components.cmake).
  onesay_validate_rtc_components()
endfunction()
