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

// Stage 2

#include "cmake_utils.hxx"

#include <iostream>
constexpr bool debug_paths = true;

void handle_file(char const* path);

int main(int argc, char** argv)
{
  for(int i = 1; i < argc; i++)
    handle_file(argv[i]);
  (void) global_cmake_write_all_changes();
}

// prototypes
void    main_handle_file(char const*const data, int data_length, const buffer& path);
size_t  get_sizeof_fd(int fd, struct stat& stat_data);
int     load_file_content(int fd, buffer& placeholder, char const*const path);
void    read_include_file_name(char const*const data, int &counter, int data_length, const buffer& path);
void    load_path_no_filename(buffer& placeholder, const char* path, size_t path_cstrlen);
void    look_for_source(buffer& header_file_path, const buffer& path, const buffer& filename); 
void    rename_ext_to_cpp(buffer& placeholder);
void    extract_filename(const buffer& path, buffer& filename_cstr);

void handle_file(const char * path)
{
  if constexpr(debug_paths)
      std::clog << "main.cpp" << ":" << __LINE__ << " Now i will be handling cstr file " << path << '\n';
  try
  {
    const size_t path_cstrlen = strlen(path);
    buffer path_without_file(path_cstrlen);
    load_path_no_filename(path_without_file, path, path_cstrlen);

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

std::vector<ino_t> explored_files;

size_t get_sizeof_fd(int fd, struct stat& stat_data)
{
  int retn = fstat(fd, &stat_data);
  if(retn < 0)
    errno_display();
  
  if(std::find(explored_files.cbegin(), explored_files.cend(), stat_data.st_ino) 
     != explored_files.cend())
  {
    constexpr char const * const skip_msg = "\e[1;32mRepetition of file!\e[0m\n";
    write(STDERR_FILENO, skip_msg, strlen(skip_msg));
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
  constexpr char const*const begin  = "#include \"";
  int begin_counter     = 0;
  int begin_end         = strlen(begin);
  int proccess_counter  = 0;

  while(proccess_counter < data_length)
  {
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
  if constexpr(debug_paths)
    std::clog << "main.cpp" << ":" << __LINE__ << " Now i discovered a new file  " << filename.buf << '\n';
  buffer final_path(path, path+(filename+1));
  strcpy(final_path.buf+path.size, filename.buf);
  if constexpr(debug_paths)
    std::clog << "main.cpp" << ":" << __LINE__ << " Now i constructed a path relative to me \e[35m" << final_path.buf << "\e[0m\n";
  handle_file(final_path.buf); // recursively handle all included files
  look_for_source(final_path, path, filename);
  return;
}

// get file directory
void load_path_no_filename(buffer& placeholder, const char* path, size_t path_cstrlen)
{
  if constexpr(debug_paths)
    std::clog << "\e[1;33mExtract path\e[0m: " << path << '\n';

  buffer filename;
  extract_filename(path, filename);

  const size_t length = path_cstrlen-filename.size+2;
  placeholder = buffer(length);
  memcpy(placeholder.buf, path, length-1);
  placeholder[length-1] = '\0';

  if constexpr(debug_paths)
    std::clog << "\e[1;33mExtracted path\e[0m: " << placeholder.buf << "\n";
}

void look_for_source(buffer& header_file_path, const buffer& path, const buffer& filename)
{
  if constexpr(debug_paths)
    std::clog << "main.cpp" << ":" << __LINE__ << " i will look for a source .cpp file for header " << filename.buf << " in \e[35mthe same directory\e[0m\n";
  rename_ext_to_cpp(header_file_path);
  struct stat src_stat_data;
  int retn = stat(header_file_path.buf, &src_stat_data);
  if(retn == -1)
  {
    if(errno == ENOENT)
      return; // not found
    else
      errno_display();
  }
  if constexpr(debug_paths)
      std::clog << "i assume source file at \e[32m" << header_file_path.buf << "\e[0m\n";
  if(std::find(explored_files.cbegin(), explored_files.cend(), src_stat_data.st_ino)
     == explored_files.cend())
  {
    buffer source_filename;
    extract_filename(header_file_path, source_filename);
    buffer new_path;
    load_path_no_filename(new_path, header_file_path.buf, header_file_path.size);
    global_cmake_add_library(new_path, source_filename);
  }
  else if constexpr(debug_paths)
    std::clog << "\e[31mAlready proccessed\e[0m\n";
  handle_file(header_file_path.buf); // handle guessed file (systematic names)
  return;
}

void    rename_ext_to_cpp(buffer& placeholder)
{
  if constexpr(debug_paths)
    std::clog << "main.cpp" << ":" << __LINE__ << " I will rename header file to source file: " << placeholder.buf << '\n';
  const size_t old_header_path_len = strlen(placeholder.buf);
  auto dot_pos = std::find(
      std::reverse_iterator<char*>(placeholder.buf+old_header_path_len),
      std::reverse_iterator<char*>(placeholder.buf),
      '.'
      );
  const int extension_length = placeholder.buf-dot_pos.base()+old_header_path_len;
  const size_t new_length = old_header_path_len+(4-extension_length);
  strcpy(placeholder.buf+new_length-4, "cpp");
  if constexpr(debug_paths)
    std::clog <<  " and i got: " << placeholder.buf << '\n';
  return;
}

void    extract_filename(const buffer& path, buffer& filename_cstr)
{
  if constexpr(debug_paths)
    std::clog << "main.cpp" << ":" << __LINE__ << " I will extract filename from: " << path.buf << '\n';
  char* end = path.buf + strlen(path.buf);
  auto last_slash = std::find(
    std::reverse_iterator<char*>(end),
    std::reverse_iterator<char*>(path.buf),
    '/');
  if(last_slash.base() == path.buf)
  {
    filename_cstr = path;
    return;
  }
  filename_cstr.extend(end-last_slash.base()+1);
  strcpy(filename_cstr.buf, last_slash.base());
  if constexpr(debug_paths)
    std::clog << " and i extracted filename: " << filename_cstr.buf << '\n';
  return;
}
