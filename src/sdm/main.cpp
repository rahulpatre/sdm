#include <iostream>
#include "requests.h"
#include <cstdint>
using namespace std;
constexpr uint64_t CHUNK_SIZE = 16ULL * 1024ULL * 1024ULL; // 16,777,216 bytes

int main(int argc, char* argv[]){
    if (argc != 2) {
        cerr << "Usage: " << argv[0] << " <URL>" << endl;
        return 1;
    }
    std::cout << "File size: " << get_file_size(argv[1]) << " bytes" << endl;
    // now download the file in chunks of 16MB and write to disk
    std::cout<<download_file(argv[1]);
    return 0;
}