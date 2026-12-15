# ==============================================================================
# Project Name : SkylandersEmul
# Author       : BB-gituser
# Description  : Firmware for Raspberry Pi Pico to emulate Skylanders hardware.
# Version      : 2.0.0 Beta
# ==============================================================================


# -- CMake Configuration  --

cmake_minimum_required(VERSION 3.13)

# C and C++ standars

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

# -- Pico SDK setup --
include(pico_sdk_import.cmake)
project(SkylandersEmul C CXX ASM)
pico_sdk_init()


# apply sreen options to the compiler
foreach(opt IN LISTS TFT_OPTIONS)
    message(">>> using: ${opt}")
    add_compile_definitions(${opt})
endforeach()

# -- Main Application --

# List of all sources
add_executable(${PROJECT_NAME}
	# main
	sources/main.c

	# app
	sources/app/app.c
	sources/app/menu.c

	# inputs
	sources/inputs/joystick.c

	# portal_system
	sources/portal_system/slots_manager.c
	sources/portal_system/utils.c

	# sd_card
	sources/sd_card/explorer.c
	sources/sd_card/hw_config.c
	sources/sd_card/setup.c

	# ui
	sources/ui/display.c

	# usb
	sources/usb/usb_descriptors.c
	sources/usb/usb_manager.c
	sources/usb/usb.c
	
	#utils
	sources/utils/queue.c
	sources/utils/stack.c
	sources/utils/log.c
	sources/utils/utils.c
	sources/utils/system.c

	#db
	sources/db/db_skylanders.c
)

# -- Add includes dir
target_include_directories(${PROJECT_NAME}
	PRIVATE
		includes
)

# -- External librairies --
add_subdirectory(pico-st7735)
add_subdirectory(no-OS-FatFS-SD-SPI-RPi-Pico/FatFs_SPI fatfs_spi_build)

# -- Link Librairies --
target_link_libraries(${PROJECT_NAME}
	pico_stdlib
	pico_rand
	hardware_spi
	st7735
	FatFs_SPI
	hardware_adc
	tinyusb_device
	pico_multicore
	pico_async_context_base
	pico_async_context_threadsafe_background
	tinyusb_board
	hardware_watchdog
)

# -- Output --
# generate output files
pico_add_extra_outputs(${PROJECT_NAME})
