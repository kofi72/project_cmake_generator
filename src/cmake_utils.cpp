#include "cmake_utils.hxx"
#include "path_utils.hxx"
#include <map>
#include <string>
#include <cstring>
#include <errno.h>
#include <stdexcept>
#include <cassert>
#include <unistd.h>
#include <algorithm>

#include <iostream>
#include <fstream>

#include "params.hxx"

std::map<buffer/*directory*/, 
  std::tuple<buffer/*libraries*/, buffer/*execs*/, buffer/*link*/>>
    global_cmake_cache;

#if scramble_targets 
  #include <sys/stat.h>
  std::map<ino_t, buffer> mapped_targets;
#endif

buffer  extract_link_name(const buffer& path, const buffer& filename)
{
  buffer link_name(filename.begin(), 
    std::find(filename.cbegin(), filename.cend(), '.'));
#if scramble_targets == false
  return link_name;
#else
    buffer path_complete_nt(get_real_path(path));
    path_complete_nt.push_back('/');
    path_complete_nt.insert(path_complete_nt.end(), filename.cbegin(), filename.cend());
    path_complete_nt.push_back('\0');
    struct stat stat_data;
    int retn = stat(path_complete_nt.data(), &stat_data);
    if(retn == -1)
      throw std::runtime_error("scrambler failed");
    if(mapped_targets.contains(stat_data.st_ino))
      return mapped_targets[stat_data.st_ino];
    for(size_t i = 0; i < scramble_length; i++)
      link_name.push_back(scramble_base[rand()%sizeof_scramble_base]);

    mapped_targets[stat_data.st_ino] = link_name;
    return link_name;
#endif
}

// returns count of files written
int global_cmake_write_all_changes()
{
  int changes = 0;

  if(read_only_dry_run)
  {
    for(const auto& real_directory : global_cmake_cache)
    {
      std::cout << std::string(real_directory.first.cbegin(), real_directory.first.cend()) << '\n'
        << std::string(std::get<0>(real_directory.second).cbegin(), std::get<0>(real_directory.second).cend())<< '\n'
        << std::string(std::get<1>(real_directory.second).cbegin(), std::get<1>(real_directory.second).cend())<< '\n'
        << std::string(std::get<2>(real_directory.second).cbegin(), std::get<2>(real_directory.second).cend())<< '\n';
    }
      return changes;
  }

  for(const auto& real_directory : global_cmake_cache)
  {
    if(not force_overwrite and (access(std::string(real_directory.first.cbegin(), real_directory.first.cend()).c_str(), F_OK) == 0))
    {
      #if scramble_targets
        std::clog  << "\e[31mTrouble! The CMakeLists.txt exists already. i will not overwrite it. target scrambler is turned on, this will surely break the project. I will continue, allowing you to handle external CMakeLists.txt integration\e[0m\n";
      #else
        std::clog << "\e[31mI refuse to overwrite an existing CMakeLists.txt!\e[0m\n";
      #endif
      std::clog << "The CMakeLists.txt in question: \n\e[33m" << std::string(real_directory.first.cbegin(), real_directory.first.cend())  << "\e[0m\n";
      continue;
    }
    else
    {
      std::ofstream current_cmakelists(std::string(real_directory.first.cbegin(), real_directory.first.cend()));
      
      current_cmakelists
        << std::string(std::get<0>(real_directory.second).cbegin(), std::get<0>(real_directory.second).cend())<< '\n'
        << std::string(std::get<1>(real_directory.second).cbegin(), std::get<1>(real_directory.second).cend())<< '\n'
        << std::string(std::get<2>(real_directory.second).cbegin(), std::get<2>(real_directory.second).cend())<< '\n';
      
      current_cmakelists.close();
      changes++;
    }
  }
  return changes;
}

constexpr const char * const cmakelists_cstr = "/CMakeLists.txt";
const size_t cmakelists_cstr_len  = strlen(cmakelists_cstr);

constexpr const char * const close_cmake_cstr = ")\n";
const size_t close_cmake_cstr_size = strlen(close_cmake_cstr);

buffer global_cmake_add_library(const buffer& path, const buffer& filename, const bool dry_run)
{
  //std::clog << "Path: " << std::string(path.cbegin(), path.cend()) << "\nFilename: " << std::string(filename.cbegin(), filename.cend()) << '\n';
  buffer path_as_str(get_real_path(path));
  path_as_str.insert(path_as_str.end(), cmakelists_cstr, cmakelists_cstr+cmakelists_cstr_len);
  // ====
  constexpr char const * const library_msg = "add_library(";
  /*constexpr*/ size_t library_msg_size = strlen(library_msg);

  buffer link_name = extract_link_name(path, filename);

  if(dry_run)
    return link_name;

  buffer compile_module(library_msg, library_msg+library_msg_size);
  compile_module.insert(compile_module.end(), link_name.cbegin(), link_name.cend());
  compile_module.push_back(' ');
  compile_module.insert(compile_module.end(), filename.cbegin(), filename.cend());
  compile_module.insert(compile_module.end(), close_cmake_cstr, close_cmake_cstr+close_cmake_cstr_size);   
  // ====
  if(global_cmake_cache.contains(path_as_str))
    std::get<0>(global_cmake_cache[path_as_str]).insert(
    std::get<0>(global_cmake_cache[path_as_str]).end(),
    compile_module.cbegin(),
    compile_module.cend());
  else
    global_cmake_cache.emplace(path_as_str, std::make_tuple(compile_module, buffer(), buffer()));

  return link_name;
}

void global_cmake_add_executable(const buffer& path, const buffer& filename)
{
  buffer path_as_str(get_real_path(path));
  path_as_str.insert(path_as_str.end(), cmakelists_cstr, cmakelists_cstr+cmakelists_cstr_len);
  // ====
  constexpr char const * const executable_msg = "add_executable(";
  /*constexpr*/ size_t executable_msg_size = strlen(executable_msg);

  buffer link_name = extract_link_name(path, filename);


  buffer compile_module(executable_msg, executable_msg+executable_msg_size);
  compile_module.insert(compile_module.end(), link_name.cbegin(), link_name.cend());
  compile_module.push_back(' ');
  compile_module.insert(compile_module.end(), filename.cbegin(), filename.cend());
  compile_module.insert(compile_module.end(), close_cmake_cstr, close_cmake_cstr+close_cmake_cstr_size);   
  // ====
  if(global_cmake_cache.contains(path_as_str))
    std::get<1>(global_cmake_cache[path_as_str]).insert(
    std::get<1>(global_cmake_cache[path_as_str]).end(),
    compile_module.cbegin(),
    compile_module.cend());
  else
    global_cmake_cache.emplace(path_as_str, std::make_tuple(buffer(), compile_module, buffer()));
}

void  global_cmake_add_directory(const buffer& path, const buffer& link_name)
{
  buffer path_as_str(get_real_path(path));
  path_as_str.insert(path_as_str.end(), cmakelists_cstr, cmakelists_cstr+cmakelists_cstr_len);
  // ====
  constexpr char const * const addsub_msg = "add_subdirectory(";
  /*constexpr*/ size_t addsub_msg_size = strlen(addsub_msg);

  buffer compile_module(addsub_msg, addsub_msg+addsub_msg_size);
  compile_module.insert(compile_module.end(), link_name.cbegin(), link_name.cend());
  compile_module.insert(compile_module.end(), close_cmake_cstr, close_cmake_cstr+close_cmake_cstr_size);   
  // ====
  if(global_cmake_cache.contains(path_as_str))
    std::get<0>(global_cmake_cache[path_as_str]).insert(
    std::get<0>(global_cmake_cache[path_as_str]).end(),
    compile_module.cbegin(),
    compile_module.cend());
  else
    global_cmake_cache.emplace(path_as_str, std::make_tuple(compile_module, buffer(), buffer()));
}


void global_cmake_link_libraries(const buffer& path, const buffer& filename, const std::set<buffer>& list)
{
  if(list.empty())
    return; // no targets to link
  buffer path_as_str(get_real_path(path));
  path_as_str.insert(path_as_str.end(), cmakelists_cstr, cmakelists_cstr+cmakelists_cstr_len);
  // ====
  constexpr char const * const link_msg = "target_link_libraries(";
  /*constexpr*/ size_t link_msg_size = strlen(link_msg);

  buffer link_name(extract_link_name(path, filename));

  buffer compile_module(link_msg, link_msg+link_msg_size);
  compile_module.insert(compile_module.end(), link_name.cbegin(), link_name.cend());
  for(const auto& item : list)
  {
    compile_module.push_back(' ');
    compile_module.insert(compile_module.end(), item.cbegin(), item.cend());
  }
  compile_module.insert(compile_module.end(), close_cmake_cstr, close_cmake_cstr+close_cmake_cstr_size);

  // ====
  if(global_cmake_cache.contains(path_as_str))
    std::get<2>(global_cmake_cache[path_as_str]).insert(
    std::get<2>(global_cmake_cache[path_as_str]).end(),
    compile_module.cbegin(),
    compile_module.cend());
  else
    global_cmake_cache.emplace(path_as_str, std::make_tuple(compile_module, buffer(), buffer()));
}
