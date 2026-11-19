cmake_minimum_required(VERSION 3.16)

project(smart_fan_native_tests C)

enable_testing()

add_executable(test_fan_logic
    test_fan_logic.c
    ../lib/hw/fan_logic.c
)

target_include_directories(test_fan_logic PRIVATE
    ../lib/hw
)

target_compile_features(test_fan_logic PRIVATE c_std_11)

add_test(
    NAME fan_logic_tests
    COMMAND test_fan_logic
)
