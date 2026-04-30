include(${CMAKE_CURRENT_LIST_DIR}/beken_generated/beken_generated.cmake)

idf_component_register(
    SRCS "ui.c" ${BEKEN_GENERATOR_SOURCES}
    INCLUDE_DIRS "include" ${BEKEN_GENERATOR_INCLUDE_DIRS}
    REQUIRES lvgl
)
