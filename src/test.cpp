#include "test.h"
#include "buffer.hxx"
#include <cstring>
#include <memory.h>
#include <time.h>
#include <cstdlib>
#include <map>
#include "path_utils.hxx"

#include <cassert>

#include <iostream>
#include <iomanip>

int main()
{
  std::ios_base::sync_with_stdio(false);
  srand(time(NULL));
  using std::cerr, std::setw;
  cerr << std::left;

  // ================
  // == path utils ==
  // ================

  try
  {
    cerr << setw(setw_off) << "Test extract filename....";
    
    constexpr char const * const cstr = "/tmp/main.cpp";
    size_t cstr_len = strlen(cstr);
    
    const buffer path(cstr, cstr+cstr_len);
    const buffer filename(extract_filename(path));

    constexpr char const * const expected_cstr = "main.cpp";
    size_t expected_cstr_len = strlen(expected_cstr);
    const buffer expected(expected_cstr, expected_cstr+expected_cstr_len);

    if(not ( expected == filename) )
      throw test_failed();
    cerr << "\e[1;32mPassed\e[0m\n";
  }
  catch (test_failed &e)
  {
    cerr << "\e[1;31mFailed\e[0m\n";
  }

  try
  {
    cerr << setw(setw_off) << "Test load bare path....";

    constexpr const char * const cpath = "/tmp/main.cpp";
    size_t cpath_len = strlen(cpath);
    constexpr const char * const exp_cpath = "/tmp/";
    size_t exp_cpath_len = strlen(exp_cpath);

    const buffer path(cpath, cpath+cpath_len);
    const buffer expected(exp_cpath, exp_cpath+exp_cpath_len);

    const buffer result = load_path_no_filename(path);

    if(not (result == expected) )
      throw test_failed();
    cerr << "\e[1;32mPassed\e[0m\n";
  }
  catch (test_failed &e)
  {
    cerr << "\e[1;31mFailed\e[0m\n";
  }

  try
  {
    cerr << setw(setw_off) << "Test rename extension....";

    constexpr char const * const filename_cstr = "main.cpp";
    size_t filename_cstr_len = strlen(filename_cstr);
    constexpr char const * const exp_filename_cstr = "main.hxx";
    size_t exp_filename_cstr_len = strlen(exp_filename_cstr);

    const buffer path(filename_cstr, filename_cstr+filename_cstr_len);
    const buffer result = rename_ext_to(path, "hxx");
    const buffer exp_result(exp_filename_cstr, exp_filename_cstr+exp_filename_cstr_len);

    if(not (result == exp_result) )
      throw test_failed();
    cerr << "\e[1;32mPassed\e[0m\n";
  }
  catch (test_failed &e)
  {
    cerr << "\e[1;31mFailed\e[0m\n";
  }

  try
  {
    cerr << setw(setw_off) << "Test rename extension short....";

    constexpr char const * const filename_cstr = "main.cpp";
    size_t filename_cstr_len = strlen(filename_cstr);
    constexpr char const * const exp_filename_cstr = "main.c";
    size_t exp_filename_cstr_len = strlen(exp_filename_cstr);

    const buffer path(filename_cstr, filename_cstr+filename_cstr_len);
    const buffer result = rename_ext_to(path, "c");
    const buffer exp_result(exp_filename_cstr, exp_filename_cstr+exp_filename_cstr_len);

    if(not (result == exp_result) )
      throw test_failed();
    cerr << "\e[1;32mPassed\e[0m\n";
  }
  catch (test_failed &e)
  {
    cerr << "\e[1;31mFailed\e[0m\n";
  }
}
