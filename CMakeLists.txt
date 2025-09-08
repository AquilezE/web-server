cmake_minimum_required(VERSION 3.10)

project(dumbhttpserver
    VERSION 1.0
    DESCRIPTION "A simple web server that supports HTTP/1.1"
    LANGUAGES CXX)

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

include_directories(src)

set(SRC_DIR src)
set(TEST_DIR test)

add_executable(dumbhttpserver
    ${SRC_DIR}/main.cc
    ${SRC_DIR}/http_server.cc
    ${SRC_DIR}/http_message.cc
)

add_executable(test_dumbhttpserver
    ${TEST_DIR}/main.cc
    ${SRC_DIR}/http_server.cc
    ${SRC_DIR}/http_message.cc
)

target_link_libraries(dumbhttpserver PRIVATE Threads::Threads)
target_link_libraries(test_dumbhttpserver PRIVATE Threads::Threads)
