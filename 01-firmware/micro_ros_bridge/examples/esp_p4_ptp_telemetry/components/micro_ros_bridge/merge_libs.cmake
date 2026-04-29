# CMake script to merge micro-ROS libraries on Windows without using complex shell commands
file(GLOB_RECURSE LIBS "${UROS_DIR}/install/lib/*.a")
file(MAKE_DIRECTORY "${UROS_DIR}/libmicroros")

foreach(LIB ${LIBS})
    get_filename_component(LIB_NAME ${LIB} NAME_WLE)
    file(MAKE_DIRECTORY "${UROS_DIR}/libmicroros/${LIB_NAME}")
    execute_process(
        COMMAND ${X_AR} x ${LIB}
        WORKING_DIRECTORY "${UROS_DIR}/libmicroros/${LIB_NAME}"
    )
    
    file(GLOB OBJS "${UROS_DIR}/libmicroros/${LIB_NAME}/*")
    foreach(OBJ ${OBJS})
        get_filename_component(OBJ_NAME ${OBJ} NAME)
        file(RENAME ${OBJ} "${UROS_DIR}/libmicroros/${LIB_NAME}-${OBJ_NAME}")
    endforeach()
    file(REMOVE_RECURSE "${UROS_DIR}/libmicroros/${LIB_NAME}")
endforeach()

file(GLOB_RECURSE ALL_OBJS "${UROS_DIR}/libmicroros/*.obj")
file(WRITE "${UROS_DIR}/libmicroros/obj_list" "")
foreach(OBJ ${ALL_OBJS})
    file(APPEND "${UROS_DIR}/libmicroros/obj_list" "${OBJ}\n")
endforeach()

execute_process(
    COMMAND ${X_AR} rc -s libmicroros.a @obj_list
    WORKING_DIRECTORY "${UROS_DIR}/libmicroros"
)

file(COPY "${UROS_DIR}/libmicroros/libmicroros.a" DESTINATION "${EXTENSIONS_DIR}")
file(REMOVE_RECURSE "${UROS_DIR}/libmicroros")
file(COPY "${UROS_DIR}/install/include/" DESTINATION "${EXTENSIONS_DIR}/include")
