#pragma once 

#include <curl/curl.h>
static size_t write_cb(void* data, size_t size, size_t nmemb, void* userp);
curl_off_t get_file_size(const std::string& url);
int download_file(const std::string& url);

struct ProbeResult {
    bool ok = false;
    long http_status = 0;        // 200 on success; 403/404/etc. on failure
    int64_t file_size = -1;      // -1 if unknown, otherwise the size in bytes (is chunking possible?)
    bool accepts_ranges = false; // true only if server supports byte ranges (is chunking possible?)
    std::string effective_url;   // final URL after redirects
    std::string filename;        // extracted from URL path
    std::string error;           // curl_easy_strerror or HTTP error reason
};

struct ProbeResult probe_url(const std::string& url);
std::string extract_file_name(const std::string &url);
