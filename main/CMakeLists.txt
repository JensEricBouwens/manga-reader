set(LIB_DIR "${CMAKE_CURRENT_LIST_DIR}/../translated-lib")
idf_component_register(
    SRCS "main.c"
         "${LIB_DIR}/i2c.c"
         "${LIB_DIR}/pcal.c"
         "${LIB_DIR}/tps.c"
         "${LIB_DIR}/sd-card.c"
         "${LIB_DIR}/wifi.c"
         "${LIB_DIR}/board-common.c"
         "${LIB_DIR}/inkplate10.c"
    INCLUDE_DIRS "." "${LIB_DIR}")
