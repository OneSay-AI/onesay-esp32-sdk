cmake_minimum_required(VERSION 3.16)

# Independent firmware Agent call project: add the OneSay SDK at components/onesay.
# The component's RTC audio/security fragment loads before application defaults.
# You may append one exact board defaults file; keep these two first.
if(NOT DEFINED SDKCONFIG_DEFAULTS)
  set(SDKCONFIG_DEFAULTS "components/onesay/sdkconfig.rtc.defaults;sdkconfig.defaults")
endif()
# OneSay's manifest needs idf-component-manager 3.1.2, the version tested; older ones can fail with a solver error.
execute_process(COMMAND python -c "import importlib.metadata as m; print(m.version('idf-component-manager'))" OUTPUT_VARIABLE ONESAY_MANAGER OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(ONESAY_MANAGER AND ONESAY_MANAGER VERSION_LESS 3.1.2)
  message(FATAL_ERROR "idf-component-manager ${ONESAY_MANAGER} is too old for the OneSay SDK. Run: python -m pip install idf-component-manager==3.1.2")
endif()
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(onesay_agent_call)
