#pragma once

struct smartfd
{
  int fd;
  smartfd(int fd);
  virtual ~smartfd();
};
