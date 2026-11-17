set(CAN_PATH ${CMAKE_SOURCE_DIR}/lib/can2040)
include(${CAN_PATH}/can2040.cmake)

# Two binaries: can_rx (receiver, can.c) and can_tx (sender, tx.c)
add_executable(can_rx can.c)
add_executable(can_tx can.c)
target_compile_definitions(can_tx PRIVATE BABBLER)

foreach(t can_rx can_tx)
  target_link_libraries(${t} PRIVATE
    pico_stdlib
    pico_multicore
    pico_async_context_freertos
    FreeRTOS-Kernel-Heap4
    can2040
  )

  # Modify to enable/disable output over UART/USB (mutually exclusive).
  pico_enable_stdio_uart(${t} 0)
  pico_enable_stdio_usb(${t} 1)

  # The CYW43 is the Wifi/Bluetooth module (pico_w), needed for LED support.
  if(PICO_CYW43_SUPPORTED)
    target_link_libraries(${t} PRIVATE pico_cyw43_arch_none)
  endif()

  # Generates the .uf2 in addition to the .elf
  pico_add_extra_outputs(${t})
endforeach()

find_program(OPENOCD openocd)
find_program(PICOTOOL picotool)

# make flash_rx / flash_tx
add_custom_target(flash_rx ${PICOTOOL} load -f $<TARGET_FILE:can_rx> DEPENDS can_rx)
add_custom_target(flash_tx ${PICOTOOL} load -f $<TARGET_FILE:can_tx> DEPENDS can_tx)
