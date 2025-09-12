#include <fcntl.h>
#include <unistd.h>
#include "smartfd.hxx"

smartfd::smartfd(int fd)
  :fd(fd) {}

smartfd::~smartfd()
{
  close(fd);
  fd = -1;
}
