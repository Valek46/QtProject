cmake_minimum_required(VERSION 3.16)
project(QtProject LANGUAGES CXX)

include(CTest)
find_package(Qt6 6.2 REQUIRED COMPONENTS Network Widgets)
set(CMAKE_AUTOMOC ON)

if(MSVC)
    add_compile_options(/utf-8)
endif()

add_library(download_core STATIC downloader.cpp downloader.h)
target_compile_features(download_core PUBLIC cxx_std_17)
target_include_directories(download_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(download_core PUBLIC Qt6::Network)

add_executable(QtProject WIN32 MACOSX_BUNDLE main.cpp mainwindow.cpp mainwindow.h)
target_link_libraries(QtProject PRIVATE download_core Qt6::Widgets)

if(BUILD_TESTING)
    find_package(Qt6 6.2 REQUIRED COMPONENTS Test)
    add_executable(downloader_tests tests/downloader_test.cpp)
    target_link_libraries(downloader_tests PRIVATE download_core Qt6::Test)
    add_test(NAME download_success COMMAND downloader_tests savesAfterCompleteDownload)
    add_test(NAME download_cancellation COMMAND downloader_tests preservesDestinationOnCancellation)
    add_test(NAME download_connection_loss COMMAND downloader_tests preservesDestinationOnConnectionLoss)
    set_tests_properties(download_success download_cancellation download_connection_loss PROPERTIES TIMEOUT 20)
endif()
