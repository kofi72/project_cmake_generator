#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "buffer.hxx"
#include "smartfd.hxx"
#include <cstring>
#include <cerrno>
#include <cstdlib>
#include <algorithm>
#include <vector>
#include <cassert>
#include "exception.hxx"
#include "path_utils.hxx"
#include <iostream>
#include <set>

constexpr const bool conserve_origin_directory = true;

#include "cmake_utils.hxx"
#include <dirent.h>
#include <sys/types.h>

#include "params.hxx"

constexpr const bool inform_rpt = false;


void handle_file(const buffer& path, const buffer& path_no_fn);
std::set<buffer> links;
std::vector<ino_t> explored_files;
std::vector<ino_t> explored_directories;

int main(int argc, char** argv)
{
  for(int i = 1; i < argc; i++)
  {
    if(handled_param(argv[i]))
      continue;
    links.clear();
    
    // get file path
    const buffer path(argv[i], argv[i]+strlen(argv[i]));
    const buffer path_no_fn(load_path_no_filename(path));
    if constexpr(conserve_origin_directory)
    {
      buffer path_no_fn_nt = path_no_fn;
      path_no_fn_nt.push_back('\0');
      DIR *origin_directory = opendir(path_no_fn_nt.data());
      struct dirent *directory_info;
      do
      {
        directory_info = readdir(origin_directory);
      }while(not (strcmp(directory_info->d_name, ".") == 0));
      
      // ensure we dont add subdirectory .
      explored_directories.push_back(directory_info->d_ino);
    } // - constexpr preserve origin dir inode

    handle_file(path, path_no_fn);

    const buffer filename(extract_filename(path));
    global_cmake_add_executable(path_no_fn, filename);
    global_cmake_link_libraries(path_no_fn, filename, links);
  }
  if(global_cmake_write_all_changes() > 0)
    return 0;
  return -1;
}

// prototypes
void    main_handle_file(buffer data, const buffer& path);
size_t  get_sizeof_fd(const int fd);
int     load_file_content(int fd, buffer& placeholder, const buffer& path);
void    read_include_file_name(const buffer& data, size_t &counter, const buffer& path);
void    look_for_source(buffer& header_file_path, const buffer& path, const buffer& filename); 

void handle_file(const buffer& path, const buffer&  path_without_file)
{
  if constexpr(debug_paths)
      std::clog << "main.cpp" << ":" << __LINE__ << " Now i will be handling cstr file " << std::string(path.cbegin(), path.cend())<< '\n';
  try
  {
    buffer cpath(path);
    cpath.push_back('\0');
    smartfd fd(open(cpath.data(), O_RDONLY));
    if(fd.fd < 0)
      errno_display();
  
    size_t file_size = get_sizeof_fd(fd.fd);
  
    buffer file_content(file_size);
    int bytes_read = load_file_content(fd.fd, file_content, path);
    file_content.resize(bytes_read);
  
    // INFO
    std::clog << "\e[1;33mProccessing\e[0m " << std::string(path.cbegin(), path.cend()) << "...\n";
  
    main_handle_file(file_content, path_without_file);
  }
  catch(errno_condition &e)
  {
    return;
  }
  catch(explored_already &e)
  {
    if constexpr(debug_paths)
      std::clog << "explored already!\n";
    return;
  }
}

size_t get_sizeof_fd(const int fd)
{
  struct stat stat_data;
  int retn = fstat(fd, &stat_data);
  if(retn < 0)
    errno_display();
  
  if(std::find(explored_files.cbegin(), explored_files.cend(), stat_data.st_ino) 
     != explored_files.cend())
  {
    if constexpr(inform_rpt)
      std::clog << "\e[1;32mRepetition of file!\e[0m\n";
    throw explored_already();
  }

  explored_files.push_back(stat_data.st_ino);
  return stat_data.st_size;
}


int load_file_content(int fd, buffer& placeholder, const buffer& path)
{
  int read_loop_bytes = 0, bytes_read = 0;
  do
  {
    read_loop_bytes += bytes_read = read(fd, placeholder.data()+read_loop_bytes, placeholder.size()-read_loop_bytes);
    if(bytes_read < 0)
      errno_display();
  }while(bytes_read);

  if(read_loop_bytes != placeholder.size())
    std::clog << "\e[1;33mWarning!\e[0m Partial read on \n" << std::string(path.cbegin(), path.cend()) << '\n';
  return read_loop_bytes;
}


void    main_handle_file(buffer data, const buffer& path)
{
  constexpr char const*const begin  = "#include\"";
  size_t begin_counter     = 0;
  size_t begin_end         = strlen(begin);
  size_t proccess_counter  = 0;

  while(proccess_counter < data.size())
  {
    if((data[proccess_counter] == ' ' or data[proccess_counter] == '\n') &&  begin[begin_counter-1] == 'e')
    {
      proccess_counter++;
      continue;
    }
    if(data[proccess_counter++] == begin[begin_counter])
    {
      begin_counter++;
      if(begin_counter == begin_end)
      {
        read_include_file_name(data, proccess_counter, path);
        begin_counter = 0;
      }
    }
    else
      begin_counter = 0;
  }
  return;
}

void read_include_file_name(const buffer& data, size_t &counter, const buffer& path)
{
  buffer filename;
  while(data[counter] != '\"')
  {
    if(counter >= data.size())
    {
      std::clog << "\e[1;31mUnexpected end of file!\e[0m\n";
      throw errno_condition();
    }
    filename.push_back(data[counter++]);
  }
  // ------------
  if constexpr(debug_paths)
    std::clog << "main.cpp" << ":" << __LINE__ << " Now i discovered a new file  " << std::string(filename.cbegin(), filename.cend()) << '\n';

  buffer final_path(path.cbegin(), path.cend());
  final_path.insert(final_path.end(), filename.cbegin(), filename.cend());

  if constexpr(debug_paths)
    std::clog << "main.cpp" << ":" << __LINE__ << " Now i constructed a path relative to me \e[35m" << std::string(final_path.cbegin(), final_path.cend())<< "\e[0m\n";

  const buffer path_only(load_path_no_filename(final_path));

  // check if we know this directory
  {
    buffer path_only_nt = path_only;
    path_only_nt.push_back('\0');
    DIR* may_be_new_directory = opendir(path_only_nt.data());
    struct dirent* directory_information;
    do
    {
      directory_information = readdir(may_be_new_directory);
    }while(not (strcmp(directory_information->d_name, ".") == 0));
    
    if(std::find(explored_directories.cbegin(), explored_directories.cend(), directory_information->d_ino)
      == explored_directories.cend())
    {
      global_cmake_add_directory(path, traverse(path, path_only));
      explored_directories.push_back(directory_information->d_ino);
    }
  }

  handle_file(final_path, path); // recursively handle included file
  look_for_source(final_path, path, filename);
  return;
}

void test_for_source(const buffer& path);

void look_for_source(buffer& header_file_path, const buffer& path, const buffer& filename)
{
  if constexpr(debug_paths)
    std::clog << "main.cpp" << ":" << __LINE__ << " i will look for a source .cpp file for header " << std::string(filename.cbegin(), filename.cend()) << " in \e[35mthe same directory\e[0m\n";
  
  header_file_path = rename_ext_to(header_file_path, "cpp");
  test_for_source(header_file_path);

  header_file_path = rename_ext_to(header_file_path, "cxx");
  test_for_source(header_file_path);

  header_file_path = rename_ext_to(header_file_path, "c");
  test_for_source(header_file_path);

  header_file_path = rename_ext_to(header_file_path, "c++");
  test_for_source(header_file_path);
  return;
}

void test_for_source(const buffer& path)
{
  struct stat src_stat_data;
  buffer cpath(path);
  cpath.push_back('\0');
  int retn = stat(path.data(), &src_stat_data);
  if(retn == -1)
  {
    if(errno == ENOENT)
      return; // not found
    else
      errno_display();
  }
  
  buffer new_path(load_path_no_filename(path));
  buffer source_filename(extract_filename(path));
  
  if constexpr(debug_paths)
      std::clog << "i assume source file at \e[32m" << std::string(path.cbegin(), path.cend()) << "\e[0m\n";

if(std::find(explored_files.cbegin(), explored_files.cend(), src_stat_data.st_ino)
     == explored_files.cend())
  {
    links.insert(global_cmake_add_library(new_path, source_filename, false));
  }
  else
  {
    if constexpr(debug_paths)
      std::clog << "\e[31mAlready proccessed\e[0m\n";
    links.insert(global_cmake_add_library(new_path, source_filename, true));
  }

  handle_file(path, new_path); // handle guessed file (systematic names)
  return;
}
