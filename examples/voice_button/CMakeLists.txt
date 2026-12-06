cmake_minimum_required(VERSION 3.16)

# Independent firmware project: add the OneSay SDK at components/onesay.
# The OneSay component owns its transitive dependencies and native isolation.
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(onesay_voice_button)
