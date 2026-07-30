zephyr_library()
zephyr_library_include_directories(${APPLICATION_SOURCE_DIR}/include)
zephyr_library_sources(src/behavior_battery_color.c)
zephyr_library_sources(src/behavior_rgb_power.c)
