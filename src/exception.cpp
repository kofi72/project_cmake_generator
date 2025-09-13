#include "exception.hxx"
#include <cstring>
#include <cerrno>
#include <iostream>

void errno_display()
{
  std::cerr << "\e[1;31msystem error:\e[0m " << strerror(errno) << '\n';
  throw errno_condition();
}
