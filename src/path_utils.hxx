#pragma once
#include "buffer.hxx"
#include <cstdlib>
#include <string>

constexpr const bool debug_paths = false;

buffer load_path_no_filename(const buffer& path);
buffer extract_filename(const buffer& path);
buffer rename_ext_to(const buffer& old_path, const char * const ext);
buffer get_real_path(buffer virt_path);
buffer traverse(buffer from, buffer to);
bool   branching_off(buffer from, buffer to);
