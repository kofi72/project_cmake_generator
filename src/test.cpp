#include "buffer.hxx"
#include <cstring>
#include <memory.h>
#include <time.h>
#include <cstdlib>

#include <cassert>

#include <iostream>
#include <iomanip>

int main()
{
  std::ios_base::sync_with_stdio(false);
  srand(time(NULL));
  using std::cerr, std::setw;
  cerr << std::left;

  constexpr int setw_off = 32;
  constexpr int sizeof_test = 4096;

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

  cerr << setw(setw_off) << "Test append operation...";
  buffer text1(6);
  strcpy(text1.buf, "Hello ");
  buffer text2(6);
  strcpy(text2.buf, "World!");
  buffer hello_world(text1);
  hello_world += text2;
  assert(strcmp(hello_world.buf, "Hello World!") == 0);
  cerr << "\e[1;32mPassed\e[0m\n";

  cerr << setw(setw_off) << "Test cstr operation...";
  buffer meow("Im a cat");
  assert(strcmp(meow.buf, "Im a cat") == 0);
  cerr << "\e[1;32mPassed\e[0m\n";

  cerr << setw(setw_off) << "Test overwrite operator...";
  buffer empty;
  assert(empty.size == 1);
  buffer yapping("woof woof meow meow woof woof woof meow meow");
  empty = yapping;
  assert(yapping.size == empty.size);
  assert(strlen(empty.buf) == yapping.size-1);
  cerr << "\e[1;32mPassed\e[0m\n";
}
