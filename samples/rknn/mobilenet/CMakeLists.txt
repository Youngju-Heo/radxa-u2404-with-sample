find_path(RKNN_INCLUDE_DIR rknn_api.h)
find_library(RKNN_LIBRARY rknnrt)
if(NOT RKNN_INCLUDE_DIR OR NOT RKNN_LIBRARY)
    message(FATAL_ERROR "RKNN requires rknn_api.h and librknnrt.so")
endif()
find_package(JPEG REQUIRED)

add_executable(rknn-mobilenet main.cpp)
target_include_directories(rknn-mobilenet PRIVATE "${RKNN_INCLUDE_DIR}")
target_link_libraries(rknn-mobilenet PRIVATE "${RKNN_LIBRARY}" JPEG::JPEG)

set(assets "${PROJECT_SOURCE_DIR}/rknn/assets")
add_test(NAME rknn-mobilenet COMMAND rknn-mobilenet
    "${assets}/mobilenet_v1.rknn" "${assets}/dog_224x224.jpg")
set_tests_properties(rknn-mobilenet PROPERTIES TIMEOUT 30)
