# The USB DFU bootloader at the start of flash. Built for size in every preset:
# it is flashed once and never updated in the field.

set(BOOTLOADER fhs-cec-bootloader)
add_executable(${BOOTLOADER})

set(BOOTLOADER_TUSB_SRCS
  ${TUSB_DIR}/tusb.c
  ${TUSB_DIR}/common/tusb_fifo.c
  ${TUSB_DIR}/device/usbd.c
  ${TUSB_DIR}/class/dfu/dfu_device.c
  ${TUSB_DIR}/portable/st/stm32_fsdev/dcd_stm32_fsdev.c
  ${TUSB_DIR}/portable/st/stm32_fsdev/fsdev_common.c
)
set(BOOTLOADER_CMSIS_SYSTEM
  ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/CMSIS/Device/ST/STM32F0xx/Source/Templates/system_stm32f0xx.c)

target_sources(${BOOTLOADER} PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/bootloader/main.c
  ${CMAKE_CURRENT_SOURCE_DIR}/bootloader/app_image.c
  ${CMAKE_CURRENT_SOURCE_DIR}/bootloader/boot.c
  ${CMAKE_CURRENT_SOURCE_DIR}/bootloader/rollback.c
  ${CMAKE_CURRENT_SOURCE_DIR}/bootloader/watchdog.c
  ${CMAKE_CURRENT_SOURCE_DIR}/Src/boot_state.c
  ${CMAKE_CURRENT_SOURCE_DIR}/bootloader/dfu.c
  ${CMAKE_CURRENT_SOURCE_DIR}/bootloader/flash.c
  ${CMAKE_CURRENT_SOURCE_DIR}/Src/usb_serial.c
  ${CMAKE_CURRENT_SOURCE_DIR}/Src/startup_stm32f0x2xx.S
  ${BOOTLOADER_CMSIS_SYSTEM}
  ${BOOTLOADER_TUSB_SRCS}
)
set_source_files_properties(${BOOTLOADER_TUSB_SRCS} ${BOOTLOADER_CMSIS_SYSTEM}
  TARGET_DIRECTORY ${BOOTLOADER} PROPERTIES COMPILE_OPTIONS "-w")

# bootloader/ first, so its tusb_config.h is the one TinyUSB finds.
target_include_directories(${BOOTLOADER} PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/bootloader
  ${CMAKE_CURRENT_SOURCE_DIR}/Inc
  ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/CMSIS/Core/Include
  ${CMAKE_CURRENT_SOURCE_DIR}/Drivers/CMSIS/Device/ST/STM32F0xx/Include
  ${TUSB_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/../driver
)
target_compile_definitions(${BOOTLOADER} PRIVATE STM32F072xB)
target_compile_options(${BOOTLOADER} PRIVATE
  ${CPU_FLAGS}
  -Os
  -g3
  $<$<COMPILE_LANGUAGE:C>:-std=gnu11 -Wall -Wextra -Wpedantic>
  $<$<COMPILE_LANGUAGE:ASM>:-x assembler-with-cpp>
)
target_link_options(${BOOTLOADER} PRIVATE
  ${CPU_FLAGS}
  -T${CMAKE_CURRENT_SOURCE_DIR}/bootloader.ld
  -L${CMAKE_CURRENT_SOURCE_DIR}
  -Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/${BOOTLOADER}.map
  --specs=nano.specs
  --specs=nosys.specs
  -nostartfiles
  -Wl,--print-memory-usage
)
set_target_properties(${BOOTLOADER} PROPERTIES
  SUFFIX ".elf"
  LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/bootloader.ld;${CMAKE_CURRENT_SOURCE_DIR}/layout.ld")
