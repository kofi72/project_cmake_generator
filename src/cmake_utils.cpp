#include "cmake_utils.hxx"
#include "path_utils.hxx"
#include <map>
#include <string>
#include <cstring>
#include <errno.h>
#include <stdexcept>
#include <cassert>
#include <unistd.h>

#include <iostream>
#include <fstream>

std::map<std::string/*directory*/, 
  std::tuple<buffer/*libraries*/, buffer/*execs*/, buffer/*link*/>>
    cache;

#if scramble_targets 
  #include <sys/stat.h>
  std::map<ino_t, buffer> mapped_targets;
#endif

buffer  extract_link_name(const buffer& path, const buffer& filename)
{
  /*constexpr*/ size_t ext_size_w_null = strlen(".cpp")+1;
  buffer link_name(filename.buf, filename.size-ext_size_w_null);
#if scramble_targets == false
  return link_name;
#else
    std::string path_as_str = get_real_path(path) + '/' + filename.buf;
    struct stat stat_data;
    int retn = stat(path_as_str.c_str(), &stat_data);
    if(retn == -1)
      throw std::runtime_error("scrambler failed");
    if(mapped_targets.contains(stat_data.st_ino))
      return mapped_targets[stat_data.st_ino];

    size_t old_link_size = link_name.size;
    link_name.extend(old_link_size+scramble_length);
    for(size_t i = 0; i < scramble_length; i++)
      link_name.buf[old_link_size+i] 
        = scramble_base[rand()%sizeof_scramble_base];

    mapped_targets[stat_data.st_ino] = link_name;
    return link_name;
#endif
}

// returns count of files written
int global_cmake_write_all_changes()
{
  int changes = 0;
  for(auto real_directory : cache)
  {
    if(access(real_directory.first.c_str(), F_OK) == 0)
    {
      #if scramble_targets
        std::clog  << "\e[31mTrouble! The CMakeLists.txt exists already. i will not overwrite it. target scrambler is turned on, this will surely break the project. I will continue, allowing you to handle external CMakeLists.txt integration\e[0m\n";
      #else
        std::clog << "\e[31mI refuse to overwrite an existing CMakeLists.txt!\e[0m\n";
      #endif
      std::clog << "The CMakeLists.txt in question: \n\e[33m" << real_directory.first << "\e[0m\n";
      continue;
    }
    else
    {
      std::ofstream current_cmakelists(real_directory.first.c_str());
      current_cmakelists
        << std::string(std::get<0>(real_directory.second).buf, std::get<0>(real_directory.second).size) << '\n'
        << std::string(std::get<1>(real_directory.second).buf, std::get<1>(real_directory.second).size) << '\n'
        << std::string(std::get<2>(real_directory.second).buf, std::get<2>(real_directory.second).size) << '\n';
      current_cmakelists.close();
      changes++;
    }
  }
  return changes;
}

std::string global_cmake_add_library(const buffer& path, const buffer& filename, const bool dry_run)
{
  std::string path_as_str = get_real_path(path) + "/CMakeLists.txt";
  // ====
  constexpr char const * const library_msg = "add_library(";
  /*constexpr*/ size_t library_msg_size = strlen(library_msg);

  buffer link_name = extract_link_name(path, filename);

  if(dry_run)
    return std::string(link_name.buf, link_name.size)+' ';;

  buffer compile_module(library_msg_size+filename.size+link_name.size+2);
  memcpy(compile_module.buf, library_msg, library_msg_size);
  memcpy(compile_module.buf+library_msg_size, link_name.buf, link_name.size);
  compile_module.buf[library_msg_size+link_name.size] = ' ';
  memcpy(compile_module.buf+library_msg_size+link_name.size+1, filename.buf, filename.size);
  memcpy(compile_module.buf+(compile_module-2), ")\n", 2);
  // ====
  if(cache.contains(path_as_str))
    std::get<0>(cache[path_as_str]) += compile_module;
  else
    cache.emplace(path_as_str, std::make_tuple(compile_module, buffer(), buffer()));

  return std::string(link_name.buf, link_name.size)+' ';;
}

void global_cmake_add_executable(const buffer& path, const buffer& filename)
{
  std::string path_as_str = get_real_path(path) + "/CMakeLists.txt";
  // ====
  constexpr char const * const executable_msg = "add_executable(";
  /*constexpr*/ size_t executable_msg_size = strlen(executable_msg);

  buffer link_name = extract_link_name(path, filename);

  buffer compile_module(executable_msg_size+filename.size+2+link_name.size);
  memcpy(compile_module.buf, executable_msg, executable_msg_size);
  memcpy(compile_module.buf+executable_msg_size, link_name.buf, link_name.size);
  compile_module.buf[executable_msg_size+link_name.size] = ' ';
  memcpy(compile_module.buf+executable_msg_size+link_name.size+1, filename.buf, filename.size);
  memcpy(compile_module.buf+(compile_module-2), ")\n", 2);
  // ====
  if(cache.contains(path_as_str))
    std::get<1>(cache[path_as_str]) += compile_module;
  else
    cache.emplace(path_as_str, std::make_tuple(buffer(), compile_module, buffer()));
}

void  global_cmake_add_directory(const buffer& path, const buffer& link_name)
{
  std::string path_as_str = get_real_path(path) + "/CMakeLists.txt";
  // ====
  constexpr char const * const addsub_msg = "add_subdirectory(";
  /*constexpr*/ size_t addsub_msg_size = strlen(addsub_msg);

  buffer compile_module(addsub_msg_size+link_name.size);
  memcpy(compile_module.buf, addsub_msg, addsub_msg_size);
  memcpy(compile_module.buf+addsub_msg_size, link_name.buf, link_name.size-1);
  compile_module += buffer(")\n", 2);
  // ====
  if(cache.contains(path_as_str))
    std::get<0>(cache[path_as_str]) += compile_module;
  else
    cache.emplace(path_as_str, std::make_tuple(compile_module, buffer(), buffer()));
}


void global_cmake_link_libraries(const buffer& path, const buffer& filename, const std::set<std::string>& list)
{
  std::string path_as_str = get_real_path(path) + "/CMakeLists.txt";
  // ====
  constexpr char const * const link_msg = "target_link_libraries(";
  /*constexpr*/ size_t link_msg_size = strlen(link_msg);

  buffer link_name(extract_link_name(path, filename));

  buffer compile_module(link_msg_size+link_name.size+1);
  memcpy(compile_module.buf, link_msg, link_msg_size);
  memcpy(compile_module.buf+link_msg_size, link_name.buf, link_name.size);
  compile_module.buf[link_msg_size+link_name.size] = ' ';
  for(auto item : list)
    compile_module += item;
  compile_module += buffer(")\n", 2);

  // ====
  if(cache.contains(path_as_str))
    std::get<2>(cache[path_as_str]) += compile_module;
  else
    cache.emplace(path_as_str, std::make_tuple(buffer(), buffer(), compile_module));
}
