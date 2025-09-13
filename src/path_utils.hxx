#pragma once
#include "buffer.hxx"
#include<cstdlib>
#include <string>

constexpr const bool debug_paths = false;

buffer traverse(const buffer& from, const buffer& to);

void        rename_ext_to(buffer& placeholder, char const*const extension);
void        extract_filename(const buffer& path, buffer& filename_cstr);
void        load_path_no_filename(buffer& placeholder, const char* path, size_t path_cstrlen);
std::string get_real_path(const buffer& virt_path);
