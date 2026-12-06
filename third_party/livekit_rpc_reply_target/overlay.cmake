# One RPC reply-destination correction; keep Component Manager's exact
# official files intact. Include only in ONESAY_RTC_ENABLED and defer until IDF
# has registered targets. No public header or struct layout changes.
function(onesay_livekit_rpc_reply_target_overlay)
  if(NOT CONFIG_ONESAY_RTC_ENABLED)
    return()
  endif()
  idf_component_get_property(livekit_lib livekit__livekit COMPONENT_LIB)
  idf_component_get_property(livekit_dir livekit__livekit COMPONENT_DIR)
  if(NOT TARGET "${livekit_lib}")
    message(FATAL_ERROR "Resolved official LiveKit target is unavailable")
  endif()
  get_target_property(already_applied "${livekit_lib}" ONESAY_RPC_REPLY_TARGET_OVERLAY)
  if(already_applied)
    return()
  endif()
  set(adapter_dir "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
  set(generated "${CMAKE_BINARY_DIR}/onesay-livekit-rpc-reply-target")
  idf_build_get_property(python PYTHON)
  execute_process(COMMAND "${python}" "${adapter_dir}/prepare.py"
    --component-dir "${livekit_dir}" --build-dir "${CMAKE_BINARY_DIR}"
    RESULT_VARIABLE prepared OUTPUT_VARIABLE output ERROR_VARIABLE error)
  if(NOT prepared EQUAL 0)
    message(FATAL_ERROR "OneSay LiveKit RPC reply-target source preparation failed: ${error}")
  endif()
  # The existing helper validates a single source match and preserves every
  # unchanged target source, include directory and option (including the
  # official private core/protocol include directories this source resolves).
  include("${adapter_dir}/../native_lifecycle/overrides.cmake")
  onesay_replace_native_target_source("${livekit_lib}" "${livekit_dir}/core/rpc_manager.c"
    0b89c5ef41bbd90506dc28bed464a0b2585ffa1d046a0a6e0472d75512a4b53e "${generated}/core")
  set_property(TARGET "${livekit_lib}" PROPERTY ONESAY_RPC_REPLY_TARGET_OVERLAY TRUE)
  set_property(DIRECTORY "${CMAKE_SOURCE_DIR}" APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${adapter_dir}/prepare.py" "${adapter_dir}/source-lock.json" "${adapter_dir}/rpc-reply-destination.patch"
    "${livekit_dir}/CMakeLists.txt" "${livekit_dir}/idf_component.yml" "${livekit_dir}/Kconfig"
    "${livekit_dir}/.component_hash" "${livekit_dir}/core/rpc_manager.c" "${livekit_dir}/core/rpc_manager.h"
    "${livekit_dir}/include/livekit_rpc.h")
endfunction()
