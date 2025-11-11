cmake_minimum_required(VERSION 3.10)
project(RFT_UDP)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
include_directories(src/common)

set(COMMON_SRC
    src/common/packet.cpp
    src/common/util.cpp
    src/common/timer.cpp
    src/common/logger.cpp
    src/common/constants.cpp
)

add_executable(rft-client
    src/client/client_main.cpp
    src/client/sender.cpp
    src/client/send_window.cpp
    src/client/congestion.cpp
    src/client/rtt.cpp
    ${COMMON_SRC}
)

add_executable(rft-server
    src/server/server_main.cpp
    src/server/receiver.cpp
    src/server/recv_window.cpp
    ${COMMON_SRC}
)
