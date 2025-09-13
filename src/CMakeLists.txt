add_library(buffer buffer.cpp)
add_library(smartfd smartfd.cpp)
add_library(CMakeUtils cmake_utils.cpp)
add_library(exception_kofi exception.cpp)
add_library(path_utils path_utils.cpp)

add_executable(test test.cpp)
target_link_libraries(test buffer path_utils)

add_executable(generate_cmake  main.cpp)
target_link_libraries(generate_cmake buffer smartfd CMakeUtils exception_kofi path_utils)
