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
  if(ownership)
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

buffer::buffer(const char* data, size_t length)
:buf(new char[length+1]), size(length+1),ownership(true)
{
  memcpy(buf, data, length);
  buf[length] = '\0';
}

buffer::buffer() noexcept
:buf(nullptr), size(0),ownership(false) {}

buffer::buffer(buffer&& other) noexcept
: buf(other.buf), size(other.size), ownership(other.ownership)
{
  other.buf = nullptr; // Minimal valid state
  other.size = 0;
  other.ownership = false;
}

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
  ownership = false;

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
int buffer::operator+(int offset) const noexcept
{
  return size+offset;
}
int buffer::operator-(int offset) const
{
  if(offset > size)
    throw std::out_of_range("attempt to use negative offset?");
  return size-offset;
}

char& buffer::operator[](int index)
{
  if(!ownership)
    throw std::logic_error("Im not the data owner!");
  if(index >= size)
    throw std::out_of_range("index is out of buffer range");
  if(index < 0)
    throw std::out_of_range("index is negative");
  return buf[index];
}

buffer& buffer::append(char what)
{
  this->extend(size+1);
  // size is updated
  buf[size-1] = what;
  return *this;
}

buffer& buffer::operator+=(const std::string &str)
{
  const size_t old_size = size;
  const size_t extension_length = str.length();
  this->extend(old_size+extension_length);
  memcpy(buf + old_size, str.data(), extension_length);
  return *this;
}
