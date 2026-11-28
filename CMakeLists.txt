target_sources(app PRIVATE ${CMAKE_CURRENT_LIST_DIR}/src/behavior_status_led.c)
target_sources_ifdef(CONFIG_OSK54_STATUS_LED app PRIVATE
  ${CMAKE_CURRENT_LIST_DIR}/src/status_led.c)
