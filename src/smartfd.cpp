#include <fcntl.h>
#include <unistd.h>
#include "smartfd.hxx"
#include "exception.hxx"

smartfd::smartfd(int fd)
  :fd(fd) 
{
  if(fd < 0)
    errno_display();
}

smartfd::~smartfd()
{
  close(fd);
  fd = -1;
}
