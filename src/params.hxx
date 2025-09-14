#pragma once
extern bool force_overwrite;
extern bool seek_stray_source_files;
extern bool read_only_dry_run;

// if returned true it means the function proccessed a valid param
bool handled_param(const char* argv_part);
