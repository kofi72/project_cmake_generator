#include "buffer.hxx"
#include <stdexcept>
#include <memory.h>
#include <cstdlib>

buffer::buffer(size_t size_of_buffer)
  :buf(new char[size_of_buffer]),size(size_of_buffer), ownership(true)
  {
  if(size_of_buffer < 1)
    throw std::runtime_error("Buffer cannot be smaller than 1");
  }

void buffer::extend(size_t new_size)
{
  if(new_size == size)
    return;
  else if(new_size < this->size)
    throw std::out_of_range("cannot fit buf content into new buffer");

  char* new_buffer = new char[new_size];
  memcpy(new_buffer, buf, this->size);

  if(ownership)
    delete[] buf;
  ownership = true;

  buf = new_buffer;
  size = new_size;
}

buffer::~buffer()
{
  if(ownership)
    delete[] buf;
}

void buffer::enslave(char * new_buf, size_t portion)
{
  delete[] buf;
  size = portion;
  buf = new_buf;
  ownership = false;
}

buffer::buffer(const buffer &to_copy)
:buf(new char[to_copy.size]),size(to_copy.size), ownership(true)
{
  memcpy( this->buf, to_copy.buf, to_copy.size);
}

buffer::buffer(const buffer &to_copy, size_t new_size)
:buf(new char[new_size]),size(new_size), ownership(true)
{
  if(new_size <= to_copy.size)
    throw std::runtime_error("Buffer cannot be inflated by less than 1");
  memcpy( this->buf, to_copy.buf, to_copy.size);
}

buffer::buffer(const char* cstr)
:buf(new char[strlen(cstr)+1]), size(strlen(cstr)+1), ownership(true)
{
  if(strlen(cstr) == 0)
    throw std::runtime_error("Buffer cannot be smaller than 1");
  strcpy(buf, cstr);
}

buffer::buffer()
:buf(new char[1]), size(1),ownership(true) {}

buffer& buffer::operator+=(const buffer& obj)
{
  size_t old_size = this->size;
  this->extend(old_size+obj.size);
  memcpy(this->buf+old_size, obj.buf, obj.size);
  return *this;
}

buffer& buffer::operator=(buffer &&obj)
{
  if(ownership)
    delete[] this->buf;
  ownership = true;

  std::swap(this->buf, obj.buf);
  std::swap(this->size, obj.size);
  std::swap(this->ownership, obj.ownership);
  return *this;
}

buffer& buffer::operator=(const buffer &obj)
{
  if(ownership)
    delete[] buf;
  ownership = true;

  buf = new char[obj.size];
  size = obj.size;
  memcpy(buf, obj.buf, obj.size);
  return *this;
}
int buffer::operator+(int offset) const
{
  return size+offset;
}
int buffer::operator-(int offset) const
{
  if(offset > size)
    throw std::out_of_range("attempt to use negative offset?");
  return size-offset;
}
