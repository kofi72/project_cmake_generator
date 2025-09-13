#pragma once

#include <cstdlib>
#include <string>

struct buffer
{
  char* buf;
  size_t size;
  bool ownership;
  buffer(size_t size_of_buffer);
  buffer(const buffer &to_copy);
  buffer(const buffer &to_copy, size_t new_size);
  buffer(const char*);
  buffer(const char*, size_t length);
  buffer() noexcept;
  buffer(buffer&& other) noexcept;
  void extend(size_t new_size);
  void enslave(char*, size_t);
  virtual ~buffer();
  buffer& operator+=(const buffer& obj);
  buffer& operator=(buffer &&obj);
  buffer& operator=(const buffer &obj);
  int operator+(int offset) const noexcept;
  int operator-(int offset) const;
  char& operator[](int index);
  buffer& append(char what);
  buffer& operator+=(const std::string &str);
};
