cmake_minimum_required(VERSION 3.16)

project(eez_rk3566 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -O3")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O3")

set(CMAKE_BUILD_TYPE Release)

set(LV_BUILD_CONF_PATH "${PROJECT_SOURCE_DIR}/lv_conf.h")

# Add subdirectory for lvgl
add_subdirectory(lvgl)

# Use pkg-config to find libraries
find_package(PkgConfig REQUIRED)

pkg_check_modules(GPIOD REQUIRED libgpiod)
pkg_check_modules(SDL2 REQUIRED sdl2)
pkg_check_modules(PNG REQUIRED libpng)

# Add GLEW using find_package or pkg_check_modules
find_package(GLEW REQUIRED)

# Alternatively, if find_package doesn't work, use pkg_check_modules for GLEW
# pkg_check_modules(GLEW REQUIRED glew)

add_executable(${PROJECT_NAME}
  src/main.c
  src/gpio.c
  src/uart.c
  src/data_save_load.c
  src/ui_handle.c
  src/i2c.c
  src/msg_send.c

  lib/ui.c
  lib/screens.c
  lib/images.c
  lib/styles.c

  lib/ui_font_20.c
  lib/ui_font_24.c
  lib/ui_font_30.c
  lib/ui_font_36.c

  lib/ui_image_barrel_empty.c
  lib/ui_image_barrel_full.c
  lib/ui_image_barrel_ing.c
  lib/ui_image_calendar_symbol.c
  lib/ui_image_home.c
  lib/ui_image_net.c
  lib/ui_image_background.c
  lib/ui_image_background1.c
  lib/ui_image_background2.c
  lib/ui_image_background3.c
  lib/ui_image_setting7.c
  lib/ui_image_warning_background.c
  lib/ui_image_warning_icon.c
  lib/ui_image_sr_back.c
  lib/ui_image_shutdown.c
  lib/ui_image_reboot.c
  lib/ui_image_power.c
  lib/ui_image_sr_restore.c
  lib/ui_image_coal.c
  lib/ui_image_rolling_circle.c
  lib/ui_image_company_logo.c
  lib/ui_image_bigcompany_logo.c

  lib/actions.c
  lib/eez-flow.cpp
  lib/vars.c
)

set_target_properties(${PROJECT_NAME} PROPERTIES OUTPUT_NAME "main")

target_include_directories(${PROJECT_NAME} PRIVATE
  ${PROJECT_SOURCE_DIR}
  ${PROJECT_SOURCE_DIR}/include
  ${PROJECT_SOURCE_DIR}/lib
  ${PROJECT_SOURCE_DIR}/lvgl
  ${GPIOD_INCLUDE_DIRS}
  ${SDL2_INCLUDE_DIRS}
  ${PNG_INCLUDE_DIRS}
  /usr/include
)

target_link_libraries(${PROJECT_NAME}
  lvgl
  pthread
  ${GPIOD_LIBRARIES}
  ${SDL2_LIBRARIES}
  ${PNG_LIBRARIES}
  cjson
  ${GLEW_LIBRARIES}
)
