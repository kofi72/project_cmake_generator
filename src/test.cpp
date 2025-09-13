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

  try
  {
    cerr << setw(setw_off) << "Testing alloc and access...";
    buffer buff1(sizeof_test);
    for(int i = 0; i < sizeof_test; i++)
      buff1.buf[i] = rand();
    cerr << "\e[1;32mPassed\e[0m\n";
    cerr << setw(setw_off) << "Test copy...";
    buffer copy_of_buff1(buff1);
    if(not(copy_of_buff1.size == buff1.size))
      throw test_failed();
    if(not(memcmp(buff1.buf, copy_of_buff1.buf, sizeof_test) == 0))
      throw test_failed();
    cerr << "\e[1;32mPassed\e[0m\n";
    cerr << setw(setw_off) << "Test inflating copy...";
    buffer bigger_copy(buff1, sizeof_test*2);
    if(not(memcmp(buff1.buf, bigger_copy.buf, sizeof_test) == 0))
      throw test_failed();
    for(int i = sizeof_test; i < sizeof_test*2; i++)
      bigger_copy.buf[i] = rand();
    cerr << "\e[1;32mPassed\e[0m\n";
  }
  catch (test_failed &e)
  {
    cerr << "\e[1;31mFailed\e[0m\n";
  }
  try
  {
    cerr << setw(setw_off) << "Test append operation...";
    buffer text1("Hello ");
    buffer text2("World!");
    buffer hello_world(text1);
    hello_world += text2;
    if(not(memcmp(hello_world.buf, "Hello \0World!\0", hello_world.size) == 0))
      throw test_failed();
    cerr << "\e[1;32mPassed\e[0m\n";
  }
  catch (test_failed &e)
  {
    cerr << "\e[1;31mFailed\e[0m\n";
  }
  try
  {
    cerr << setw(setw_off) << "Test cstr operation...";
    buffer meow("Im a cat");
    if(not(strcmp(meow.buf, "Im a cat") == 0))
      throw test_failed();
    cerr << "\e[1;32mPassed\e[0m\n";
  }
  catch (test_failed &e)
  {
    cerr << "\e[1;31mFailed\e[0m\n";
  }
  try
  {
    cerr << setw(setw_off) << "Test overwrite operator...";
    buffer empty;
    if(not(empty.size == 0))
      throw test_failed();
    if(not(empty.buf == nullptr))
      throw test_failed();
    buffer yapping("woof woof meow meow woof woof woof meow meow");
    empty = yapping;
    if(not(yapping.size == empty.size))
      throw test_failed();
    if(not(strlen(empty.buf) == yapping.size-1))
      throw test_failed();
    cerr << "\e[1;32mPassed\e[0m\n";
  }
  catch (test_failed &e)
  {
    cerr << "\e[1;31mFailed\e[0m\n";
  }
  try
  {
    cerr << setw(setw_off) << "Test append operator 2...";
    buffer empty;
    buffer non_empty("yesh");
    empty += non_empty;
    if(not(empty.size == 5))
      throw test_failed();
    if(not(strcmp(empty.buf, "yesh") == 0))
      throw test_failed();
    cerr << "\e[1;32mPassed\e[0m\n";
    cerr << setw(setw_off) << "Test append operator 3...";
    empty += non_empty;
    if(not(empty.size == 10))
      throw test_failed();
    if(not(strcmp(empty.buf, "yesh") == 0))
      throw test_failed();
    if(not(memcmp(empty.buf, "yesh\0yesh", 10) == 0))
      throw test_failed();
    cerr << "\e[1;32mPassed\e[0m\n";
  }
  catch (test_failed &e)
  {
    cerr << "\e[1;31mFailed\e[0m\n";
  }
  try
  {
    cerr << setw(setw_off) << "Test append operator 4...";
    buffer buff1("text");
    buffer buff2(buff1);
    buffer buff3("/notext");
    buff2+=buff3;
    constexpr const char * const expected = "text\0/notext\0";
    if(not(memcmp(buff2.buf, expected, 13) == 0))
      throw test_failed();
    if(not(buff2.size == 13))
      throw test_failed();
    cerr << "\e[1;32mPassed\e[0m\n";
  }
  catch (test_failed &e)
  {
    cerr << "\e[1;31mFailed\e[0m\n";
  }
  try
  {
    cerr << setw(setw_off) << "Test append operator 5...";
    std::map<char, buffer> test_map;
    test_map.emplace('\0', "test");
    test_map['\0'] += buffer(" continue");
    if(not(memcmp(test_map['\0'].buf, "test\0 continue\0", 15) == 0))
      throw test_failed();
    cerr << "\e[1;32mPassed\e[0m\n";
  }
  catch (test_failed &e)
  {
    cerr << "\e[1;31mFailed\e[0m\n";
  }
  try
  {
    cerr << setw(setw_off) << "Test replace....";
    buffer placeholder;
    constexpr char const*const msg = "replacement";
    placeholder = msg;
    if(not(strcmp(placeholder.buf, msg) == 0))
      throw test_failed();
    cerr << "\e[1;32mPassed\e[0m\n";
  }
  catch (test_failed &e)
  {
    cerr << "\e[1;31mFailed\e[0m\n";
  }
  try
  {
    cerr << setw(setw_off) << "Test alloc memcpy....";
    buffer placeholder(sizeof_test);
    constexpr char const*const msg = "replacement";
    placeholder = msg;
    if(not(strcmp(placeholder.buf, msg) == 0))
      throw test_failed();
    cerr << "\e[1;32mPassed\e[0m\n";
  }
  catch (test_failed &e)
  {
    cerr << "\e[1;31mFailed\e[0m\n";
  }

  try
  {
    cerr << setw(setw_off) << "Test limited cstr constr....";
    buffer placeholder("meow", 2);
    if(not(strcmp(placeholder.buf, "me") == 0))
      throw test_failed();
    cerr << "\e[1;32mPassed\e[0m\n";
  }
  catch (test_failed &e)
  {
    cerr << "\e[1;31mFailed\e[0m\n";
  }

  try
  {
    cerr << setw(setw_off) << "Test += string....";
    buffer placeholder("meow", 2);
    placeholder += std::string("ow");
    if(not(memcmp(placeholder.buf, "me\0ow", 5) == 0))
      throw test_failed();
    cerr << "\e[1;32mPassed\e[0m\n";
  }
  catch (test_failed &e)
  {
    cerr << "\e[1;31mFailed\e[0m\n";
  }

  // ================
  // == path utils ==
  // ================

  try
  {
    cerr << setw(setw_off) << "Test extract filename....";
    buffer path("/tmp/main.cpp");
    buffer filename;
    extract_filename(path, filename);
    if(not(strcmp(filename.buf, "main.cpp") == 0))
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
    buffer path(cpath);
    load_path_no_filename(path, cpath, strlen(cpath));
    if(not(strcmp(path.buf, "/tmp/") == 0))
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
    buffer path("main.cpp");
    rename_ext_to(path, "hxx");
    if(not(strcmp(path.buf, "main.hxx") == 0))
      throw test_failed();
    cerr << "\e[1;32mPassed\e[0m\n";
  }
  catch (test_failed &e)
  {
    cerr << "\e[1;31mFailed\e[0m\n";
  }
}
