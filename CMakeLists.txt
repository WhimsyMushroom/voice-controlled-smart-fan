cmake_minimum_required(VERSION 3.16.0)

list(APPEND EXTRA_COMPONENT_DIRS
    "${CMAKE_CURRENT_LIST_DIR}/lib/aws"
    "${CMAKE_CURRENT_LIST_DIR}/lib/wifi"
    "${CMAKE_CURRENT_LIST_DIR}/lib/hw"
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

project(smart_fan)