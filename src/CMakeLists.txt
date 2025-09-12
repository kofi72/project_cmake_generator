add_library(buffer buffer.cpp)
add_library(smartfd smartfd.cpp)
add_library(CMakeUtils cmake_utils.cpp)
add_library(exception_kofi exception.cpp)

add_executable(test test.cpp)
target_link_libraries(test buffer)

add_executable(gen_no_red main.cpp)
target_link_libraries(gen_no_red buffer smartfd CMakeUtils exception_kofi)
