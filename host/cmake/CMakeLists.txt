cmake_minimum_required(VERSION 3.5)

add_compile_definitions(REAL_HARDWARE_ENV=0)

#set(CMAKE_CXX_COMPILER "/usr/bin/g++")
set(CMAKE_C_COMPILER "/usr/bin/gcc")
set(CMAKE_C_FLAGS_RELEASE "${CMAKE_C_FLAGS_RELEASE} -fPIC -Wall -O0 -pthread -lm -lrt")
set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG} -lstdc++ -g -fPIC -I./ -Wall -O0 -D__UAPI_DEF_IF_IFREQ=1 -pthread -lrt -lm")
project(APP_PRJ)
set(SRC_PATH ${CMAKE_CURRENT_SOURCE_DIR}/../src)

link_directories("${CMAKE_CURRENT_SOURCE_DIR}/")

file(GLOB_RECURSE SRC_ALL ${SRC_PATH}/*.c)
add_executable(APP ${SRC_ALL})
# 设置可执行文件输出目录
set_target_properties(
    APP
    PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_CURRENT_SOURCE_DIR}/debug"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/release"
)

target_link_libraries (APP APEX_LIB -lrt -lpthread -ldl -lm)
target_include_directories (APP PUBLIC ${SRC_PATH})
