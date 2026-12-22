#pragma once 

#include <curl/curl.h>
#include <string>
#include <cstdint>
#include <sys/types.h>

constexpr int64_t CHUNK_SIZE = 16LL * 1024ULL * 1024ULL; // 16,777,216 bytes
constexpr int num_threads = 4; // Default number of threads for chunked download

struct ProbeResult {
    bool ok = false;
    long http_status = 0;        // 200 on success; 403/404/etc. on failure
    int64_t file_size = -1;      // -1 if unknown, otherwise the size in bytes (is chunking possible?)
    bool accepts_ranges = false; // true only if server supports byte ranges (is chunking possible?)
    std::string effective_url;   // final URL after redirects
    std::string filename;        // extracted from URL path
    std::string error;           // curl_easy_strerror or HTTP error reason
};

struct ChunkContext{
    int fd;
    int64_t start;
    bool res = false;
};

static size_t write_cb(void* data, size_t size, size_t nmemb, void* userp);
curl_off_t get_file_size(const std::string& url);
int download_file(const ProbeResult& result);



struct ProbeResult probe_url(const std::string& url);
std::string extract_file_name(const std::string &url);
size_t new_write_cb(void* data, size_t size, size_t nmemb, void* userp);


void download_chunk(struct ChunkContext &ctx, struct ProbeResult &result);

std::string getfileid(const ProbeResult &result);