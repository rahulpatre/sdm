#include <iostream>
#include "requests.h"
#include <cstdint>
using namespace std;
constexpr uint64_t CHUNK_SIZE = 16ULL * 1024ULL * 1024ULL; // 16,777,216 bytes

void print_probe_result(const ProbeResult& res) {
    std::cout << "--- Probe Result ---\n"
              << "OK:             " << (res.ok ? "true" : "false") << "\n"
              << "HTTP Status:    " << res.http_status << "\n"
              << "File Size:      " << res.file_size << " bytes\n"
              << "Accepts Ranges: " << (res.accepts_ranges ? "true" : "false") << "\n"
              << "Effective URL:  " << res.effective_url << "\n"
              << "Filename:       " << res.filename << "\n"
              << "Error:          " << (res.error.empty() ? "none" : res.error) << "\n"
              << "--------------------\n";
}

int main(int argc, char* argv[]){
    if (argc != 2) {
        cerr << "Usage: " << argv[0] << " <URL>" << endl;
        return 1;
    }
    curl_global_init(CURL_GLOBAL_ALL); //enable basic features across all platfroms could use CURL_GLOBAL_WINDOWS smtg
    std::cout << "File size: " << get_file_size(argv[1]) << " bytes" << endl;
    struct ProbeResult probe_result = probe_url(argv[1]);
    print_probe_result(probe_result);
    // now download the file in chunks of 16MB and write to disk
    std::cout<<download_file(argv[1]);
    curl_global_cleanup();  // cleanup the initial init (reverse order of operations)
    return 0;
}