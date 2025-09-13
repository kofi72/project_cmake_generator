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

constexpr const bool inform_rpt = false;


void handle_file(char const* path, const buffer& path_no_fn);
std::set<std::string> links;
std::vector<ino_t> explored_files;
std::vector<ino_t> explored_directories;

int main(int argc, char** argv)
{
  for(int i = 1; i < argc; i++)
  {
    links.clear();
    
    // get file path
    const size_t path_cstrlen = strlen(argv[i]);
    buffer path_without_file(path_cstrlen);
    load_path_no_filename(path_without_file, argv[i], path_cstrlen);
    if constexpr(conserve_origin_directory)
    {
      DIR *origin_directory = opendir(path_without_file.buf);
      struct dirent *directory_info;
      do
      {
        directory_info = readdir(origin_directory);
      }while(not (strcmp(directory_info->d_name, ".") == 0));
      
      // ensure we dont add subdirectory .
      explored_directories.push_back(directory_info->d_ino);
    } // - constexpr preserve origin dir inode

    handle_file(argv[i], path_without_file);
    global_cmake_add_executable(path_without_file, strrchr(argv[i], '/')+1);
    global_cmake_link_libraries(path_without_file, strrchr(argv[i], '/')+1, links);
  }
  (void) global_cmake_write_all_changes();
}

// prototypes
void    main_handle_file(char const*const data, int data_length, const buffer& path);
size_t  get_sizeof_fd(int fd, struct stat& stat_data);
int     load_file_content(int fd, buffer& placeholder, char const*const path);
void    read_include_file_name(char const*const data, int &counter, int data_length, const buffer& path);
void    look_for_source(buffer& header_file_path, const buffer& path, const buffer& filename); 

void handle_file(const char * path, const buffer& path_without_file)
{
  if constexpr(debug_paths)
      std::clog << "main.cpp" << ":" << __LINE__ << " Now i will be handling cstr file " << path << '\n';
  try
  {
    if constexpr(debug_paths)
      std::clog << "main.cpp" << ":" << __LINE__ << "I extracted a char[] path: " << std::string(path_without_file.buf, path_without_file.size) << '\n';

    smartfd fd(open(path, O_RDONLY));
    if(fd.fd < 0)
      errno_display();
  
    struct stat stat_data;
    size_t file_size = get_sizeof_fd(fd.fd, stat_data);
  
    buffer file_content(file_size);
    int bytes_read = load_file_content(fd.fd, file_content, path);
  
    // INFO
    std::clog << "\e[1;33mProccessing\e[0m " << path << "...\n";
  
    main_handle_file(file_content.buf, bytes_read, path_without_file);
  }
  catch(errno_condition &e)
  {
    return;
  }
  catch(explored_already &e)
  {
    return;
  }
}

size_t get_sizeof_fd(int fd, struct stat& stat_data)
{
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


int load_file_content(int fd, buffer& placeholder, char const*const path)
{
  int read_loop_bytes = 0, bytes_read = 0;
  do
  {
    read_loop_bytes += bytes_read = read(fd, placeholder.buf+read_loop_bytes, placeholder-read_loop_bytes);
    if(bytes_read < 0)
      errno_display();
  }while(bytes_read);

  if(read_loop_bytes != placeholder.size)
  {
    constexpr char const*const error_msg = "\e[1;33mWarning!\e[0m Partial read on \n";
    write(STDERR_FILENO, error_msg, strlen(error_msg)-1);
    write(STDERR_FILENO, path, strlen(path));
    write(STDERR_FILENO, error_msg+strlen(error_msg)-1, 1);
  }
  return read_loop_bytes;
}


void main_handle_file(char const*const data, int data_length,
  const buffer& path)
{
  constexpr char const*const begin  = "#include\"";
  int begin_counter     = 0;
  int begin_end         = strlen(begin);
  int proccess_counter  = 0;

  while(proccess_counter < data_length)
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
        read_include_file_name(data, proccess_counter, data_length, path);
        begin_counter = 0;
      }
    }
    else
      begin_counter = 0;
  }
  return;
}

void read_include_file_name(char const*const data, int &counter, int data_length, const buffer& path)
{
  int filename_size = 256, filename_index = 0;
  buffer filename(filename_size);
  while(data[counter] != '\"')
  {
    if(counter >= data_length)
    {
      std::clog << "\e[1;31mUnexpected end of file!\e[0m\n";
      throw errno_condition();
    }
    filename.buf[filename_index++] = data[counter++];
    if(filename_index == filename_size)
    {
      filename_size += 512;
      filename.extend(filename_size);
    }
  }
  filename.buf[filename_index] = '\0';
  // ------------
  if constexpr(debug_paths)
    std::clog << "main.cpp" << ":" << __LINE__ << " Now i discovered a new file  " << filename.buf << '\n';

  buffer final_path(path, path+filename.size);

  strcpy(final_path.buf+path.size-1, filename.buf);

  if constexpr(debug_paths)
    std::clog << "main.cpp" << ":" << __LINE__ << " Now i constructed a path relative to me \e[35m" << final_path.buf << "\e[0m\n";

  buffer path_only;
  load_path_no_filename(path_only, final_path.buf, final_path.size);

  // check if we know this directory
  DIR* may_be_new_directory = opendir(path_only.buf);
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

  handle_file(final_path.buf, path); // recursively handle included file
  look_for_source(final_path, path, filename);
  return;
}

void test_for_source(const buffer& path);

void look_for_source(buffer& header_file_path, const buffer& path, const buffer& filename)
{
  if constexpr(debug_paths)
    std::clog << "main.cpp" << ":" << __LINE__ << " i will look for a source .cpp file for header " << filename.buf << " in \e[35mthe same directory\e[0m\n";
  
  rename_ext_to(header_file_path, "cpp");
  test_for_source(header_file_path);

  rename_ext_to(header_file_path, "cxx");
  test_for_source(header_file_path);
  return;
}

void test_for_source(const buffer& path)
{
  struct stat src_stat_data;
  int retn = stat(path.buf, &src_stat_data);
  if(retn == -1)
  {
    if(errno == ENOENT)
      return; // not found
    else
      errno_display();
  }
  
  buffer new_path;
  load_path_no_filename(new_path, path.buf, path.size);
  buffer source_filename;
  extract_filename(path, source_filename);
  
  if constexpr(debug_paths)
      std::clog << "i assume source file at \e[32m" << path.buf << "\e[0m\n";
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
  handle_file(path.buf, new_path); // handle guessed file (systematic names)
  return;
}
