#include <iostream>
#include <iomanip>
#include <cstring>
#include "params.hxx"

bool force_overwrite          = false;
bool seek_stray_source_files  = false; // TODO
bool read_only_dry_run        = false;

constexpr const char * const force = "--force";
constexpr const char * const stray = "--stray";
constexpr const char * const rdonl = "--dry-run";

constexpr const char * const help  = "--help";
constexpr const size_t setw_help_size = 10;

// if returned true it means the function proccessed a valid param
bool handled_param(const char* argv_part)
{
  if(strcmp(argv_part, help) == 0)
  {
    std::clog << std::left << "[HELP]\n\e[31m" << std::setw(setw_help_size) << force << "\e[0m Force overwrite all found CMakeLists.txt\n"
      << "\e[32m" << std::setw(setw_help_size) << stray << "\e[0m look through source directories for unknown inodes\n"
      << "\e[33m" << std::setw(setw_help_size) << rdonl << "\e[0m Dont change anything, just send info to STDOUT\n";
  }
  else if(strcmp(argv_part, force) == 0)
    force_overwrite         = true;
  else if(strcmp(argv_part, stray) == 0)
    seek_stray_source_files = true;
  else if(strcmp(argv_part, rdonl) == 0)
    read_only_dry_run       = true;
  else return false;
  return true;
}
