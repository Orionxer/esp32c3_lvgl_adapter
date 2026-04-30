include(${CMAKE_CURRENT_LIST_DIR}/beken_generated/beken_generated.cmake)

idf_component_register(
    SRCS "ui.c" "watch_ui/watch_ui.c" ${BEKEN_GENERATOR_SOURCES}
    INCLUDE_DIRS "include" "watch_ui" ${BEKEN_GENERATOR_INCLUDE_DIRS}
    REQUIRES lvgl
)
