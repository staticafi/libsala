set(THIS_TARGET_NAME sala)

file(GLOB_RECURSE "${THIS_TARGET_NAME}_HPP" "./include/${THIS_TARGET_NAME}/*.hpp")
file(GLOB_RECURSE "${THIS_TARGET_NAME}_CPP" "./src/*.cpp")

add_library(${THIS_TARGET_NAME}
    "${${THIS_TARGET_NAME}_HPP}"
    "${${THIS_TARGET_NAME}_CPP}"
    )

if(CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
    target_compile_options(${THIS_TARGET_NAME} PUBLIC "/wd4996")
else()
    target_compile_options(${THIS_TARGET_NAME} PUBLIC "-Wno-deprecated")
endif()

set_target_properties(${THIS_TARGET_NAME} PROPERTIES
    DEBUG_OUTPUT_NAME "${THIS_TARGET_NAME}_${CMAKE_SYSTEM_NAME}_Debug"
    RELEASE_OUTPUT_NAME "${THIS_TARGET_NAME}_${CMAKE_SYSTEM_NAME}_Release"
    RELWITHDEBINFO_OUTPUT_NAME "${THIS_TARGET_NAME}_${CMAKE_SYSTEM_NAME}_RelWithDebInfo"
    )

if(BUILD_TESTING)
    add_executable(sala-aligned-malloc-test tests/aligned_malloc.cpp)
    target_link_libraries(sala-aligned-malloc-test PRIVATE sala)
    add_test(NAME sala-aligned-malloc COMMAND sala-aligned-malloc-test)
endif()

if(DEFINED LIBSALA_INSTALL_DIR)
    install(TARGETS ${THIS_TARGET_NAME} DESTINATION "${LIBSALA_INSTALL_DIR}")
endif(DEFINED LIBSALA_INSTALL_DIR)
