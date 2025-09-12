#include <vector>
#include <map>
#include "buffer.hxx"
#include <string>

extern std::map<std::string/*directory*/, buffer/*content*/> cache;

// returns count of files written
int global_cmake_write_all_changes();
void global_cmake_add_library(buffer path, buffer filename);
