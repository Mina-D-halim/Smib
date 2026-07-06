cmake_minimum_required(VERSION 3.20)
project(smib_firmware C ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_subdirectory(bootloader)
add_subdirectory(application)
