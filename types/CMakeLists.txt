cmake_minimum_required(VERSION 3.22)

set(MYLIB types)
set(SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR})

add_library(${MYLIB} STATIC
    ${SRC_DIR}/stringt.c 
)

target_include_directories(
    ${MYLIB} PUBLIC
        ${SRC_DIR}/include
)

target_link_libraries(
    ${MYLIB} PRIVATE 
        common
)
