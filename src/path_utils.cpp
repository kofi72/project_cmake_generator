#include "path_utils.hxx"
#include <iostream>
#include <cstring>
#include <algorithm>
#include <cstdlib>
#include <limits.h>

// get file directory
buffer load_path_no_filename(const buffer& path)
{
  if constexpr(debug_paths)
    std::clog << "\e[1;33mExtract path\e[0m: " << std::string(path.cbegin(), path.cend()) << '\n';

  const auto last_slash_it = std::find(path.crbegin(), path.crend(), '/');

  const buffer path_no_fn(path.cbegin(), last_slash_it.base());

  if constexpr(debug_paths)
    std::clog << "\e[1;33mExtracted path\e[0m: " << std::string(path_no_fn.cbegin(),  path_no_fn.cend()) << "\n";

  return path_no_fn;
}

buffer extract_filename(const buffer& path)
{
  if constexpr(debug_paths)
    std::clog << "path_utils.cpp" << ":" << __LINE__ << " I will extract filename from: " << std::string(path.cbegin(), path.cend()) << '\n';
  const auto last_slash = std::find(path.crbegin(), path.crend(), '/');

  if(last_slash == path.crend())
  {
    if constexpr(debug_paths)
      std::clog << " and there was nothing to extract\n";
    return path;
  }

  const buffer filename(last_slash.base(), path.cend());
  if constexpr(debug_paths)
    std::clog << " and i extracted filename: " << std::string(filename.cbegin(), filename.cend()) << '\n';
  return filename;
}

buffer rename_ext_to(const buffer& old_path, const char * const ext)
{
  const size_t new_ext_len = strlen(ext);
  if constexpr(debug_paths)
    std::clog << "path_utils.cpp" << ":" << __LINE__ << " I will rename header file to source file: " << std::string(old_path.cbegin(), old_path.cend()) << '\n';
  const size_t old_header_path_len = old_path.size();

  const auto dot_pos = std::find(old_path.crbegin(), old_path.crend(), '.');

  const int ext_length /*old ext*/ = std::distance(dot_pos.base(), old_path.cend());
  const size_t new_length = old_path.size()+(new_ext_len-ext_length);
  
  buffer new_path;
  new_path.reserve(new_length);

  new_path.insert(new_path.end(), old_path.begin(), dot_pos.base());
  new_path.insert(new_path.end(), ext, ext+new_ext_len);

  if constexpr(debug_paths)
    std::clog <<  " and i got: " << std::string(new_path.cbegin(), new_path.cend()) << '\n';
  return new_path;
}

buffer get_real_path(buffer virt_path)
{
  virt_path.push_back('\0');
  char* retn = realpath(virt_path.data(), NULL);
  if(NULL == retn)
  {
    if(errno == ENOENT)
    {
      const buffer copy = virt_path;
      virt_path[0] = '.';
      virt_path[1] = '/';
      virt_path.insert(virt_path.begin()+2, copy.cbegin(), copy.cend());

      retn = realpath(virt_path.data(), NULL);
      if(retn == NULL)
        throw std::runtime_error("Failed to resolve real path");
    }
    else
      throw std::runtime_error(strerror(errno));
  }
  buffer retn_final(retn, retn+strlen(retn));
  free(retn);
  return retn_final;
}

buffer traverse(buffer from, buffer to)
{
  from.push_back('\0');
  to.push_back('\0');
  // both paths are relative to us
  char *bgn = realpath(from.data(), NULL),
    *end = realpath(to.data(), NULL);

  if(bgn== NULL or end == NULL)
    throw std::runtime_error("could not resolve real path");

  size_t i = 0;
  while(bgn[i] && end[i] && (bgn[i] == end[i]))
    i++;
  i++;

  buffer result;
  result.reserve(PATH_MAX);
  
  // First lets back up until first shared directory
  constexpr char const * const back_up = "../";
  constexpr const size_t back_up_size = 3;

  for(size_t bgn_i = i; bgn[bgn_i]; bgn_i++)
  {
    if(bgn[bgn_i] == '/')
      result.insert(result.end(), back_up, back_up+back_up_size);
  }

  // Now lets step into the different directory

  const char * path_rest = end+i;

  result.insert(result.end(), path_rest, path_rest+strlen(path_rest));

  if constexpr(debug_paths)
    std::clog << "The relative dir is: " << std::string(result.cbegin(), result.cend()) << '\n';

  free(bgn);
  free(end);
  result.shrink_to_fit();
  return result;
}

bool   branching_off(buffer from, buffer to)
{
  from.push_back('\0');
  to.push_back('\0');
  // both paths are relative to us
  char *bgn = realpath(from.data(), NULL),
    *end = realpath(to.data(), NULL);

  if(bgn== NULL or end == NULL)
    throw std::runtime_error("could not resolve real path");

  size_t i = 0;
  while(bgn[i] && end[i] && (bgn[i] == end[i]))
    i++;
  // if none are NULL they differ (based on while loop)
  // that means `to` is not branching off `from`
  if(bgn[i] && end[i])
    return false;
  // up to this point paths were identical, now from is NULL
  // this means `to` is deeper than `from` as long as `to` is not NULL
  if((not bgn[i]) and end[i])
    return true;
  else // `from` continues or ends, however `to` ends or differs
       // in any case `to` is not branching off
    return false;
}
