cmake_minimum_required(VERSION 3.10)
project(BilibiliTool)

# 设置C++标准 - 需要C++20因为Logger使用了concept特性
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 查找依赖包
find_package(PkgConfig REQUIRED)

pkg_check_modules(FFMPEG REQUIRED
    libavformat
    libavcodec
    libavutil
    libswresample
    libswscale
)

add_definitions(${FFMPEG_CFLAGS_OTHER})

# 查找CURL
find_package(CURL REQUIRED)
if(NOT CURL_FOUND)
    message(FATAL_ERROR "CURL not found!")
endif()

# 包含目录
include_directories(
    ${CURL_INCLUDE_DIRS}
    ${FFMPEG_INCLUDE_DIRS}
    ${CMAKE_CURRENT_LIST_DIR}/include
    ${CMAKE_CURRENT_LIST_DIR}/inl
)

# 源文件
set(SOURCES
    ${CMAKE_CURRENT_LIST_DIR}/src/BilibiliBasic.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/BilibiliClient.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/BilibiliToolApp.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/Config.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/Network.cpp
    ${CMAKE_CURRENT_LIST_DIR}/src/Recorder.cpp
)

# 创建可执行文件
add_executable(bilibili_tool ${SOURCES})

# 链接库
target_link_libraries(bilibili_tool
    ${CURL_LIBRARIES}
    pthread
    ${FFMPEG_LIBRARIES}
)

# 编译选项
target_compile_options(bilibili_tool PRIVATE
    -Wall
    -Wextra
    -O2
)

# 安装规则
install(TARGETS bilibili_tool DESTINATION bin)