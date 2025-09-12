#include "cmake_utils.hxx"
#include <map>
#include <limits.h>
#include <cstdlib>
#include <string>
#include <cstring>
#include <errno.h>
#include <stdexcept>
#include <cassert>

#include <iostream>

std::map<std::string/*directory*/, buffer/*content*/> cache;

// returns count of files written
int global_cmake_write_all_changes()
{
  for(auto real_directory : cache)
  {
    std::cerr << "Directory: " << real_directory.first << '\n'
    << std::string(real_directory.second.buf, real_directory.second.size) << '\n';
  }
  return 0;
}

void global_cmake_add_library(buffer path, buffer filename)
{
  path.extend(path.size+1);
  path.buf[path.size-1] = '\0';
  buffer real_path(PATH_MAX);
  char* retn = realpath(path.buf, real_path.buf);
  if(real_path.buf != retn)
  {
    if(errno == ENOENT)
    {
      buffer path_fix("./");
      path_fix += path;
      retn = realpath(path_fix.buf, real_path.buf);
      if(retn != real_path.buf)
        throw std::runtime_error("Failed to resolve real path");
    }
    else
      throw std::runtime_error(strerror(errno));
  }
  std::string path_as_str = real_path.buf;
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
    cache[path_as_str] += compile_module;
  else
    cache.emplace(path_as_str, compile_module);
}
