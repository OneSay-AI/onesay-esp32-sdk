idf_component_register(
  SRCS
    "src/protocol/frame.c"
    "src/protocol/event_decoder.c"
    "src/protocol/application_session_contract.c"
    "src/protocol/delegation_contract.c"
    "src/control/response.c"
    "src/control/path.c"
    "src/control/client.c"
    "src/buffer/replay_ring.c"
    "src/reconnect/policy.c"
    "src/runtime/client.c"
    "src/observability/diagnostics.c"
    "src/network/websocket_transport.c"
    "src/network/control_http.c"
  INCLUDE_DIRS "include"
  PRIV_INCLUDE_DIRS "third_party/jsmn"
  PRIV_REQUIRES espressif__esp_websocket_client tcp_transport esp_timer esp_http_client
)

if(CMAKE_BUILD_EARLY_EXPANSION)
  return()
endif()

if(CONFIG_ONESAY_CUSTOM_ENDPOINTS_CHECK)
  if(NOT CONFIG_ONESAY_CUSTOM_CONTROL_API_URL MATCHES "^https://." OR NOT CONFIG_ONESAY_CUSTOM_REALTIME_URL MATCHES "^wss://."
      OR CONFIG_ONESAY_CUSTOM_CONTROL_API_URL MATCHES "custom\\.invalid" OR CONFIG_ONESAY_CUSTOM_REALTIME_URL MATCHES "custom\\.invalid")
    fail_at_build_time(onesay_custom_endpoints
      "ONESAY_ENVIRONMENT_CUSTOM needs an https CONFIG_ONESAY_CUSTOM_CONTROL_API_URL and a wss CONFIG_ONESAY_CUSTOM_REALTIME_URL."
      "Set both in sdkconfig.defaults before idf.py set-target, or in idf.py menuconfig (OneSay)."
      "Firmware that only uses the SDK's built-in Production addresses can set CONFIG_ONESAY_CUSTOM_ENVIRONMENT=n.")
  endif()
endif()

# Build private Task copies after IDF has created all dependency targets.
# Keep the shared targets and the RTC adapter outside the Task namespace.
include("${CMAKE_CURRENT_LIST_DIR}/third_party/native_lifecycle/task_isolation.cmake")
set_property(GLOBAL PROPERTY ONESAY_NATIVE_LIFECYCLE_DIR "${CMAKE_CURRENT_LIST_DIR}/third_party/native_lifecycle")
set_property(GLOBAL PROPERTY ONESAY_TASK_SDK_LIB "${COMPONENT_LIB}")
cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL onesay_task_native_isolation)

if(CONFIG_ONESAY_RTC_ENABLED)
  # Private adapter sources are absent from the Task-only graph. The exact
  # official dependency and its public media dependencies come from the existing
  # conditional component manifest, never from modified managed sources.
  target_sources(${COMPONENT_LIB} PRIVATE
    "src/rtc/admission.c"
    "src/rtc/client.c"
    "src/rtc/native.c"
    "src/rtc/publication.c"
    "src/rtc/audio.c"
    "src/rtc/pcm_source.c"
    "src/rtc/pcm_render.c"
    "src/rtc/packet.c"
    "src/rtc/packet_native.c"
    "src/rtc/packet_owner.c"
    "src/rtc/agents.c"
    "src/rtc/stream_owner.c"
    "src/rtc/stream_native.c"
    "src/rtc/rpc_owner.c"
    "src/rtc/rpc_native.c"
    "src/network/signaling_stack.c"
  )
  # LiveKit's signaling client sets no task stack; upstream source stays unmodified.
  # -u pulls the wrapper's object from this archive: only LiveKit's archive refers to it, after --wrap.
  target_link_options(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=esp_websocket_client_init" "-Wl,-u,__wrap_esp_websocket_client_init")
  include("${CMAKE_CURRENT_LIST_DIR}/third_party/livekit_audio_name/overlay.cmake")
  cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL onesay_livekit_audio_name_overlay)
  include("${CMAKE_CURRENT_LIST_DIR}/third_party/livekit_rpc_reply_target/overlay.cmake")
  cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL onesay_livekit_rpc_reply_target_overlay)
  include("${CMAKE_CURRENT_LIST_DIR}/third_party/livekit_signal_reassembly/overlay.cmake")
  cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL onesay_livekit_signal_reassembly_overlay)
  include("${CMAKE_CURRENT_LIST_DIR}/third_party/idf_compat/config.cmake")
  onesay_validate_rtc_build_config()
  include("${CMAKE_CURRENT_LIST_DIR}/third_party/idf_compat/compat.cmake")
  cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL onesay_rtc_idf_compat)
endif()
