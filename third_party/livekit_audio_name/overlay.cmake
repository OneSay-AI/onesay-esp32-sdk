# Lifecycle cleanup for official LiveKit Room creation and media teardown;
# keep Component Manager's exact official files intact.
# Include only in ONESAY_RTC_ENABLED and defer until IDF has registered targets.
function(onesay_livekit_audio_name_overlay)
  if(NOT CONFIG_ONESAY_RTC_ENABLED)
    return()
  endif()
  get_property(sdk_lib GLOBAL PROPERTY ONESAY_TASK_SDK_LIB)
  if(NOT TARGET "${sdk_lib}")
    message(FATAL_ERROR "OneSay RTC SDK target is unavailable")
  endif()
  idf_component_get_property(livekit_lib livekit__livekit COMPONENT_LIB)
  idf_component_get_property(livekit_dir livekit__livekit COMPONENT_DIR)
  if(NOT TARGET "${livekit_lib}")
    message(FATAL_ERROR "Resolved official LiveKit target is unavailable")
  endif()
  get_target_property(already_applied "${livekit_lib}" ONESAY_AUDIO_NAME_OVERLAY)
  if(already_applied)
    return()
  endif()
  set(adapter_dir "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
  set(generated "${CMAKE_BINARY_DIR}/onesay-livekit-audio-name")
  idf_build_get_property(python PYTHON)
  execute_process(COMMAND "${python}" "${adapter_dir}/prepare.py"
    --component-dir "${livekit_dir}" --build-dir "${CMAKE_BINARY_DIR}"
    RESULT_VARIABLE prepared OUTPUT_VARIABLE output ERROR_VARIABLE error)
  if(NOT prepared EQUAL 0)
    message(FATAL_ERROR "OneSay LiveKit lifecycle cleanup source preparation failed: ${error}")
  endif()
  # This helper already validates a single source match and preserves every
  # unchanged target source and dependency. No replacement component is created.
  include("${adapter_dir}/../native_lifecycle/overrides.cmake")
  onesay_replace_native_target_source("${livekit_lib}" "${livekit_dir}/core/livekit.c"
    fadecf99b5dbf66add5685369f4ad3b6b3190256384f6a77d35063f6f0e24ccd "${generated}/core")
  onesay_replace_native_target_source("${livekit_lib}" "${livekit_dir}/core/engine.c"
    c3299df95a081029762944bb57c50ded71cfc249bcd899f419fa1ad9f9e142f6 "${generated}/core")
  set_property(TARGET "${livekit_lib}" PROPERTY ONESAY_AUDIO_NAME_OVERLAY TRUE)
  set_property(DIRECTORY "${CMAKE_SOURCE_DIR}" APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${adapter_dir}/prepare.py" "${adapter_dir}/source-lock.json" "${adapter_dir}/audio-track-name.patch"
    "${livekit_dir}/CMakeLists.txt" "${livekit_dir}/idf_component.yml" "${livekit_dir}/Kconfig"
    "${livekit_dir}/.component_hash"
    "${livekit_dir}/core/livekit.c" "${livekit_dir}/core/engine.c")
endfunction()
