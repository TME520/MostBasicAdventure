cmake_minimum_required(VERSION 3.16)

project(MostBasicAdventure VERSION 0.1.0 LANGUAGES CXX)

find_package(SDL2 REQUIRED CONFIG)
find_package(SDL2_image REQUIRED CONFIG)

add_executable(most-basic-adventure src/main.cpp)
target_compile_features(most-basic-adventure PRIVATE cxx_std_17)
target_compile_options(most-basic-adventure PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>)
target_link_libraries(most-basic-adventure PRIVATE SDL2::SDL2 SDL2_image::SDL2_image)

if(TARGET SDL2::SDL2main)
    target_link_libraries(most-basic-adventure PRIVATE SDL2::SDL2main)
endif()

add_custom_command(TARGET most-basic-adventure POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:most-basic-adventure>/assets"
    COMMENT "Copying game assets")

include(GNUInstallDirs)
install(TARGETS most-basic-adventure RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(DIRECTORY assets/ DESTINATION ${CMAKE_INSTALL_BINDIR}/assets)

