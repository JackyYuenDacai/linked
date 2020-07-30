cmake_minimum_required(VERSION 3.13)
#project name
project(LinkedProcess)

#head file path
include_directories(
    include
    include/interpreter
)

#source directory 
aux_source_directory(src DIR_SRCS)
aux_source_directory(src/interpreter INT_SRC)
#set environment variable
set(SRC
    ${DIR_SRCS}
)

#set extern libraries
set(LIBRARIES
)
add_library(linked-log
    src/log.cpp
)
add_executable(interpreter 
    ${INT_SRC}
)
#add link library
target_link_libraries(interpreter linked-log ${LIBRARIES})