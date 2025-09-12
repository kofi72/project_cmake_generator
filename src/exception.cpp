#include "exception.hxx"
#include <unistd.h>
#include <cstring>
#include <cerrno>

void errno_display()
{
  constexpr char const*const error_msg = "\e[1;31msystem error:\e[0m \n";
  write(STDERR_FILENO, error_msg, strlen(error_msg)-1);
  write(STDERR_FILENO, strerror(errno), strlen(strerror(errno)));
  write(STDERR_FILENO, error_msg+strlen(error_msg)-1, 1);
  throw errno_condition();
}
