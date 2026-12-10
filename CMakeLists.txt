cmake_minimum_required(VERSION 3.21)
project(SpaceLens VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_BINARY_DIR}/bin")

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets)
find_program(CARGO_EXECUTABLE cargo REQUIRED)

if(WIN32)
    set(ENGINE_EXECUTABLE "${CMAKE_BINARY_DIR}/cargo/release/space-engine.exe")
else()
    set(ENGINE_EXECUTABLE "${CMAKE_BINARY_DIR}/cargo/release/space-engine")
endif()

file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/engine/src/*.rs")
add_custom_command(
    OUTPUT "${ENGINE_EXECUTABLE}"
    COMMAND "${CMAKE_COMMAND}" -E env "CARGO_TARGET_DIR=${CMAKE_BINARY_DIR}/cargo" "${CARGO_EXECUTABLE}" build --release --manifest-path "${CMAKE_CURRENT_SOURCE_DIR}/engine/Cargo.toml"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/engine/Cargo.toml" ${ENGINE_SOURCES}
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/engine"
    VERBATIM
)
add_custom_target(space_engine ALL DEPENDS "${ENGINE_EXECUTABLE}")

add_executable(SpaceLens
    app/src/main.cpp
    app/src/MainWindow.cpp
    app/src/MainWindow.h
    app/src/TreemapWidget.cpp
    app/src/TreemapWidget.h
)

target_link_libraries(SpaceLens PRIVATE Qt6::Widgets)
set_target_properties(SpaceLens PROPERTIES WIN32_EXECUTABLE ON)
target_include_directories(SpaceLens PRIVATE app/src)
add_dependencies(SpaceLens space_engine)

add_custom_command(TARGET SpaceLens POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${ENGINE_EXECUTABLE}" "$<TARGET_FILE_DIR:SpaceLens>"
    VERBATIM
)

install(TARGETS SpaceLens RUNTIME DESTINATION .)
install(PROGRAMS "${ENGINE_EXECUTABLE}" DESTINATION .)
