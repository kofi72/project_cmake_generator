#include "path_utils.hxx"
#include <iostream>
#include <cstring>
#include <algorithm>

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

void    rename_ext_to(buffer& placeholder, const char * const ext)
{
  //with null-termination
  const size_t ext_len = strlen(ext);
  if constexpr(debug_paths)
    std::clog << "main.cpp" << ":" << __LINE__ << " I will rename header file to source file: " << placeholder.buf << '\n';
  const size_t old_header_path_len = strlen(placeholder.buf);
  auto dot_pos = std::find(
      std::reverse_iterator<char*>(placeholder.buf+old_header_path_len),
      std::reverse_iterator<char*>(placeholder.buf),
      '.'
      );
  const int extension_length /*old ext*/= placeholder.buf-dot_pos.base()+old_header_path_len;
  const size_t new_length = old_header_path_len+(ext_len-extension_length);
  strcpy(placeholder.buf+new_length-ext_len, ext);
  if constexpr(debug_paths)
    std::clog <<  " and i got: " << placeholder.buf << '\n';
  return;
}
