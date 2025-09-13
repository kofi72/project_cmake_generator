#include "test.h"
#include "buffer.hxx"
#include <cstring>
#include <memory.h>
#include <time.h>
#include <cstdlib>
#include <map>

#include <cassert>

#include <iostream>
#include <iomanip>

int main()
{
  std::ios_base::sync_with_stdio(false);
  srand(time(NULL));
  using std::cerr, std::setw;
  cerr << std::left;

  {
    cerr << setw(setw_off) << "Testing alloc and access...";
    buffer buff1(sizeof_test);
    for(int i = 0; i < sizeof_test; i++)
      buff1.buf[i] = rand();
    cerr << "\e[1;32mPassed\e[0m\n";
    cerr << setw(setw_off) << "Test copy...";
    buffer copy_of_buff1(buff1);
    assert(copy_of_buff1.size == buff1.size);
    assert(memcmp(buff1.buf, copy_of_buff1.buf, sizeof_test) == 0);
    cerr << "\e[1;32mPassed\e[0m\n";
    cerr << setw(setw_off) << "Test inflating copy...";
    buffer bigger_copy(buff1, sizeof_test*2);
    assert(memcmp(buff1.buf, bigger_copy.buf, sizeof_test) == 0);
    for(int i = sizeof_test; i < sizeof_test*2; i++)
      bigger_copy.buf[i] = rand();
    cerr << "\e[1;32mPassed\e[0m\n";
  }
  {
    cerr << setw(setw_off) << "Test append operation...";
    buffer text1("Hello ");
    buffer text2("World!");
    buffer hello_world(text1);
    hello_world += text2;
    assert(memcmp(hello_world.buf, "Hello \0World!\0", hello_world.size) == 0);
    cerr << "\e[1;32mPassed\e[0m\n";
  }
  {
    cerr << setw(setw_off) << "Test cstr operation...";
    buffer meow("Im a cat");
    assert(strcmp(meow.buf, "Im a cat") == 0);
    cerr << "\e[1;32mPassed\e[0m\n";
  }
  {
    cerr << setw(setw_off) << "Test overwrite operator...";
    buffer empty;
    assert(empty.size == 0);
    assert(empty.buf == nullptr);
    buffer yapping("woof woof meow meow woof woof woof meow meow");
    empty = yapping;
    assert(yapping.size == empty.size);
    assert(strlen(empty.buf) == yapping.size-1);
    cerr << "\e[1;32mPassed\e[0m\n";
  }
  {
    cerr << setw(setw_off) << "Test append operator 2...";
    buffer empty;
    buffer non_empty("yesh");
    empty += non_empty;
    assert(empty.size == 5);
    assert(strcmp(empty.buf, "yesh") == 0);
    cerr << "\e[1;32mPassed\e[0m\n";
    cerr << setw(setw_off) << "Test append operator 3...";
    empty += non_empty;
    assert(empty.size == 10);
    assert(strcmp(empty.buf, "yesh") == 0);
    assert(memcmp(empty.buf, "yesh\0yesh", 10) == 0);
    cerr << "\e[1;32mPassed\e[0m\n";
  }
  {
    cerr << setw(setw_off) << "Test append operator 4...";
    buffer buff1("text");
    buffer buff2(buff1);
    buffer buff3("/notext");
    buff2+=buff3;
    constexpr const char * const expected = "text\0/notext\0";
    assert(memcmp(buff2.buf, expected, 13) == 0);
    assert(buff2.size == 13);
    cerr << "\e[1;32mPassed\e[0m\n";
  }
  {
    cerr << setw(setw_off) << "Test append operator 5...";
    std::map<char, buffer> test_map;
    test_map.emplace('\0', "test");
    test_map['\0'] += " continue";
    assert(memcmp(test_map['\0'].buf, "test\0 continue\0", 15) == 0);
    cerr << "\e[1;32mPassed\e[0m\n";
  }
  {
    cerr << setw(setw_off) << "Test replace....";
    buffer placeholder;
    placeholder = "replacement";
    cerr << "\e[1;32mPassed\e[0m\n";
  }
  {
    cerr << setw(setw_off) << "Test alloc memcpy....";
    buffer placeholder(sizeof_test);
    placeholder = "replacement";
    cerr << "\e[1;32mPassed\e[0m\n";
  }
}
