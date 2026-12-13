cmake_minimum_required(VERSION 3.10)

project(AudioPlayer C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_executable(AudioPlayer 
src/wave.c
src/audio_player.c
src/queue.c
)

target_include_directories(AudioPlayer PRIVATE header lib)

if(UNIX AND NOT APPLE)
    target_link_libraries(AudioPlayer PRIVATE m pthread dl)
endif()