#include "cmake_utils.hxx"
#include "path_utils.hxx"
#include <map>
#include <string>
#include <cstring>
#include <errno.h>
#include <stdexcept>
#include <cassert>

#include <iostream>

std::map<std::string/*directory*/, 
  std::tuple<buffer/*libraries*/, buffer/*execs*/, buffer/*link*/>>
    cache;

// returns count of files written
int global_cmake_write_all_changes()
{
  for(auto real_directory : cache)
  {
    std::cerr << "Directory: " << real_directory.first << '\n'
    << std::string(std::get<0>(real_directory.second).buf, std::get<0>(real_directory.second).size) << '\n'
    << std::string(std::get<1>(real_directory.second).buf, std::get<1>(real_directory.second).size) << '\n'
    << std::string(std::get<2>(real_directory.second).buf, std::get<2>(real_directory.second).size) << '\n';
  }
  return 0;
}

buffer global_cmake_add_library(const buffer& path, const buffer& filename)
{
  std::string path_as_str = get_real_path(path) + "/CMakeLists.txt";
  // ====
  constexpr char const * const library_msg = "add_library(";
  constexpr size_t library_msg_size = strlen(library_msg);

  assert(filename.size > 4);
  buffer compile_module(library_msg_size+filename.size*2-2);
  memcpy(compile_module.buf, library_msg, library_msg_size);
  memcpy(compile_module.buf+library_msg_size, filename.buf, filename.size-5);
  compile_module.buf[library_msg_size+(filename-5)] = ' ';
  memcpy(compile_module.buf+library_msg_size+(filename-4), filename.buf, filename.size);
  memcpy(compile_module.buf+(compile_module-2), ")\n", 2);
  // ====
  if(cache.contains(path_as_str))
    std::get<0>(cache[path_as_str]) += compile_module;
  else
    cache.emplace(path_as_str, std::make_tuple(compile_module, buffer(), buffer()));

  buffer retn(filename.buf, filename.size-4);
  retn[filename.size-5] = ' ';
  return retn;
}

void global_cmake_add_executable(const buffer& path, const buffer& filename)
{
  std::string path_as_str = get_real_path(path) + "/CMakeLists.txt";
  // ====
  constexpr char const * const executable_msg = "add_executable(";
  constexpr size_t executable_msg_size = strlen(executable_msg);

  assert(filename.size > 4);
  buffer compile_module(executable_msg_size+filename.size*2-2);
  memcpy(compile_module.buf, executable_msg, executable_msg_size);
  memcpy(compile_module.buf+executable_msg_size, filename.buf, filename.size-5);
  compile_module.buf[executable_msg_size+(filename-5)] = ' ';
  memcpy(compile_module.buf+executable_msg_size+(filename-4), filename.buf, filename.size);
  memcpy(compile_module.buf+(compile_module-2), ")\n", 2);
  // ====
  if(cache.contains(path_as_str))
    std::get<1>(cache[path_as_str]) += compile_module;
  else
    cache.emplace(path_as_str, std::make_tuple(buffer(), compile_module, buffer()));
}

void global_cmake_link_libraries(const buffer& path, const buffer& filename, const buffer& list)
{
  std::string path_as_str = get_real_path(path) + "/CMakeLists.txt";
  // ====
  constexpr char const * const executable_msg = "target_link_libraries(";
  constexpr size_t executable_msg_size = strlen(executable_msg);

  assert(filename.size > 4);
  buffer compile_module(executable_msg_size+filename.size-(filename-5));
  memcpy(compile_module.buf, executable_msg, executable_msg_size);
  memcpy(compile_module.buf+executable_msg_size, filename.buf, filename.size-5);
  compile_module.buf[executable_msg_size+(filename-5)] = ' ';
  compile_module += list;
  compile_module += buffer(")\n", 2);
  // ====
  if(cache.contains(path_as_str))
    std::get<2>(cache[path_as_str]) += compile_module;
  else
    cache.emplace(path_as_str, std::make_tuple(buffer(), buffer(), compile_module));
}
