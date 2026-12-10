cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME master)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user sources here
    Core/Src/fk_master.c
    Core/Src/fk_bridge.c
    Core/Src/fk_fan_pwm.c
    Core/Src/ds18b20.c
    Core/Src/ds18b20_decode.c
    ${CMAKE_SOURCE_DIR}/../common/Src/app_uart_protocol.c
    ${CMAKE_SOURCE_DIR}/../common/Src/app_fan_policy.c
    ${CMAKE_SOURCE_DIR}/../common/Src/fk_link.c
    ${CMAKE_SOURCE_DIR}/../common/Src/fk_sensor_math.c
    ${CMAKE_SOURCE_DIR}/../common/Board/fk_adc.c
    # ADC4 is not enabled in the .ioc yet; see the define below.
    Drivers/STM32WBAxx_HAL_Driver/Src/stm32wbaxx_hal_adc.c
    Drivers/STM32WBAxx_HAL_Driver/Src/stm32wbaxx_hal_adc_ex.c
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined include paths
    ${CMAKE_SOURCE_DIR}/../common/Inc
    ${CMAKE_SOURCE_DIR}/../common/Board
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
    # Drop this once ADC4 is enabled in CubeMX.
    HAL_ADC_MODULE_ENABLED
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx

    # Add user defined libraries
)
