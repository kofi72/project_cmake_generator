#include <vector>
#include <map>
#include "buffer.hxx"
#include <string>
#include <tuple>
#include <set>

#define scramble_targets false
#if scramble_targets 
constexpr const size_t scramble_length = 3;
constexpr char scramble_base[] = {
    'a','b','c','d','e','f','g','h','i','j','k','l','m',
        'n','o','p','q','r','s','t','u','v','w','x','y','z',
            'A','B','C','D','E','F','G','H','I','J','K','L','M',
                'N','O','P','Q','R','S','T','U','V','W','X','Y','Z'
                };
constexpr size_t sizeof_scramble_base = sizeof(scramble_base);
#endif

extern std::map<std::string/*directory*/, 
  std::tuple<buffer/*libraries*/, buffer/*execs*/, buffer/*link*/>> 
    cache;

// returns count of files written
int     global_cmake_write_all_changes();

std::string  global_cmake_add_library
    (const buffer& path, const buffer& filename, const bool dry_run);

void    global_cmake_add_directory
    (const buffer&, const buffer& link_name);

void    global_cmake_add_executable
    (const buffer& path, const buffer& filename);

void    global_cmake_link_libraries
    (const buffer& path, const buffer& filename, const std::set<std::string>& list);

buffer  extract_link_name
    (const buffer& path, const buffer& filename);
