#ifndef HASH_H
#define HASH_H

#include <string>
std::string sha256(const std::string& str);
std::string localhash(const std::string filename);

#endif // HASH_H
