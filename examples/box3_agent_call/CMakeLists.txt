cmake_minimum_required(VERSION 3.16)

# The BOX-3 reference example: put the OneSay SDK at components/onesay, and run setup_codec_board.py once.
if(NOT EXISTS "${CMAKE_CURRENT_LIST_DIR}/components/codec_board/CMakeLists.txt")
  message(FATAL_ERROR "codec_board is missing. Run: python setup_codec_board.py (see README.md)")
endif()
if(NOT DEFINED SDKCONFIG_DEFAULTS)
  set(SDKCONFIG_DEFAULTS "components/onesay/sdkconfig.rtc.defaults;sdkconfig.agent_call.defaults;sdkconfig.defaults")
endif()
# OneSay's manifest needs idf-component-manager 3.1.2, the version tested; older ones can fail with a solver error.
execute_process(COMMAND python -c "import importlib.metadata as m; print(m.version('idf-component-manager'))" OUTPUT_VARIABLE ONESAY_MANAGER OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
if(ONESAY_MANAGER AND ONESAY_MANAGER VERSION_LESS 3.1.2)
  message(FATAL_ERROR "idf-component-manager ${ONESAY_MANAGER} is too old for the OneSay SDK. Run: python -m pip install idf-component-manager==3.1.2")
endif()
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(onesay_box3_agent_call)
