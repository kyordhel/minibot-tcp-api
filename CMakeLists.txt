cmake_minimum_required(VERSION 3.14)
project(minibot-tcp-api)

## Compile as C++14
set(CMAKE_CXX_STANDARD 14)
find_package(Boost REQUIRED COMPONENTS thread filesystem)

# set(MINIBOT_CLIPS60_BIN_PATH ${CMAKE_CURRENT_SOURCE_DIR}/bin/tcpCLIPS60)
include(minibot-driver.cmake)

if( (DEFINED MINIBOT_TCP_API_BUILD_TEST) AND MINIBOT_TCP_API_BUILD_TEST )
  set(MINIBOT_TCP_API_BUILD_CLIENT TRUE)
  set(MINIBOT_TCP_API_BUILD_SERVER TRUE)
elseif(
        ( NOT DEFINED MINIBOT_TCP_API_BUILD_TEST   ) AND
        ( NOT DEFINED MINIBOT_TCP_API_BUILD_CLIENT ) AND
        ( NOT DEFINED MINIBOT_TCP_API_BUILD_SERVER )
  )
  set(MINIBOT_TCP_API_BUILD_CLIENT TRUE)
  set(MINIBOT_TCP_API_BUILD_SERVER TRUE)
  set(MINIBOT_TCP_API_BUILD_TEST   TRUE)
endif()

set(ROOT_BIN_DIR ${CMAKE_SOURCE_DIR}/bin)
set(ROOT_LIB_DIR ${CMAKE_SOURCE_DIR}/lib)

set(EXECUTABLE_OUTPUT_PATH "${ROOT_BIN_DIR}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${ROOT_LIB_DIR}")

# ## ##################################################################
# Server library
# ## ##################################################################
if( (DEFINED MINIBOT_TCP_API_BUILD_SERVER) AND MINIBOT_TCP_API_BUILD_SERVER)

add_library(minibot-server STATIC
  ${CMAKE_CURRENT_SOURCE_DIR}/src/server.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/session.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/tcp_message.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/request.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/reply.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/hal.cpp
)

target_include_directories(minibot-server
  PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include/minibot
  PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(minibot-server
  minibot-driver
)

endif()

# ## ##################################################################
# Client library
# ## ##################################################################
if( (DEFINED MINIBOT_TCP_API_BUILD_CLIENT) AND MINIBOT_TCP_API_BUILD_CLIENT)

add_library(minibot-client STATIC
  ${CMAKE_CURRENT_SOURCE_DIR}/src/client.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/request.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/reply.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/hal.cpp
)

target_include_directories(minibot-client
  PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include/minibot
  PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)

endif()

# ## ##################################################################
# Test executables
# ## ##################################################################
if( (DEFINED MINIBOT_TCP_API_BUILD_TEST) AND MINIBOT_TCP_API_BUILD_TEST )

add_executable(test-client
  ${CMAKE_CURRENT_SOURCE_DIR}/test/client.cpp
)

target_include_directories(test-client
  PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(test-client
  minibot-client
  Boost::thread
)

add_executable(test-server
  ${CMAKE_CURRENT_SOURCE_DIR}/test/server.cpp
)

target_include_directories(test-server
  PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(test-server
  minibot-server
  Boost::thread
)

endif()
