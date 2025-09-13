#include <vector>
#include <map>
#include "buffer.hxx"
#include <string>
#include <tuple>

extern std::map<std::string/*directory*/, 
  std::tuple<buffer/*libraries*/, buffer/*execs*/, buffer/*link*/>> 
    cache;

// returns count of files written
int     global_cmake_write_all_changes();

buffer  global_cmake_add_library
    (const buffer& path, const buffer& filename);

void    global_cmake_add_executable
    (const buffer& path, const buffer& filename);

void global_cmake_link_libraries
    (const buffer& path, const buffer& filename, const buffer& list);

