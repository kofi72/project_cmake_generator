#include "path_utils.hxx"
#include <iostream>
#include <cstring>
#include <algorithm>
#include <cstdlib>
#include <limits.h>

// get file directory
void load_path_no_filename(buffer& placeholder, const char* path, size_t path_cstrlen)
{
  if constexpr(debug_paths)
    std::clog << "\e[1;33mExtract path\e[0m: " << path << '\n';

  const size_t length = strrchr(path, '/')-path;
  placeholder = buffer(path, length+1);

  if constexpr(debug_paths)
    std::clog << "\e[1;33mExtracted path\e[0m: " << placeholder.buf << "\n";
}

void    extract_filename(const buffer& path, buffer& filename_cstr)
{
  if constexpr(debug_paths)
    std::clog << "path_utils.cpp" << ":" << __LINE__ << " I will extract filename from: " << path.buf << '\n';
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
  const size_t ext_len = strlen(ext)+1;
  if constexpr(debug_paths)
    std::clog << "path_utils.cpp" << ":" << __LINE__ << " I will rename header file to source file: " << placeholder.buf << '\n';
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

std::string get_real_path(const buffer& virt_path)
{
  char* retn = realpath(virt_path.buf, NULL);
  if(NULL == retn)
  {
    if(errno == ENOENT)
    {
      buffer path_fix("./");
      path_fix += virt_path;
      retn = realpath(path_fix.buf, NULL);
      if(retn == NULL)
        throw std::runtime_error("Failed to resolve real path");
    }
    else
      throw std::runtime_error(strerror(errno));
  }
  std::string retn_str = retn;
  free(retn);
  return retn_str;
}

// both buffers below are to be NULL terminated
buffer traverse(const buffer& from, const buffer& to)
{
  // both paths are relative to us
  char *bgn = realpath(from.buf, NULL),
    *end = realpath(to.buf, NULL);

  if(bgn== NULL or end == NULL)
    throw std::runtime_error("could not resolve real path");

  size_t i = 0;
  while(bgn[i] && end[i] && (bgn[i] == end[i]))
    i++;
  i++;

  size_t result_index = 0;
  buffer result(PATH_MAX);
  
  // First lets back up until first shared directory

  result.buf[result_index++] = '.';
  result.buf[result_index++] = '.';
  result.buf[result_index++] = '/';

  for(size_t bgn_i = i; bgn[bgn_i]; bgn_i++)
  {
    if(bgn[bgn_i] == '/')
    {
      result.buf[result_index++] = '.';
      result.buf[result_index++] = '.';
      result.buf[result_index++] = '/';
    }
  }

  // Now lets step into the different directory

  strcpy(result.buf+result_index, end+i);

  std::cerr << "The relative dir is: " << result.buf << '\n';

  free(bgn);
  free(end);
  return buffer(result.buf); // this constructor shrinks buffer to fit cstr
}
