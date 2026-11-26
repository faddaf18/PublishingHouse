cmake_minimum_required(VERSION 3.16)
project(PublishingHouse VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)          # нужен для operator<=> и std::erase_if
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# Работает и с Qt 6, и с Qt 5
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp src/*.h)

add_executable(PublishingHouse ${SOURCES})
target_include_directories(PublishingHouse PRIVATE src)
target_link_libraries(PublishingHouse PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

if(MSVC)
    target_compile_options(PublishingHouse PRIVATE /utf-8)   # русские строки в исходниках
endif()
