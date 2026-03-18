# FreeRTOS integration - fetches kernel and configures
set(FREERTOS_PORT GCC_ARM_CM4F CACHE STRING "FreeRTOS port")
set(FREERTOS_HEAP 4 CACHE STRING "FreeRTOS heap implementation")

# freertos_config must exist before FetchContent - provides FreeRTOSConfig.h path
add_library(freertos_config INTERFACE)
target_include_directories(freertos_config INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/../Inc
)
target_compile_definitions(freertos_config INTERFACE projCOVERAGE_TEST=0)

include(FetchContent)
FetchContent_Declare(
    freertos_kernel
    GIT_REPOSITORY https://github.com/FreeRTOS/FreeRTOS-Kernel.git
    GIT_TAG        V11.0.1
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(freertos_kernel)

# Ensure FreeRTOSConfig.h is found - add include to port target explicitly
target_include_directories(freertos_kernel_port PUBLIC
    ${CMAKE_SOURCE_DIR}/Inc
)

# FreeRTOS kernel and port need Cortex-M4F flags (same as main project)
target_compile_options(freertos_kernel PRIVATE
    -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb
)
target_compile_options(freertos_kernel_port PRIVATE
    -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb
)
