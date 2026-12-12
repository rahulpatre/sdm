#pragma once 

#include <curl/curl.h>
static size_t write_cb(void* data, size_t size, size_t nmemb, void* userp);
curl_off_t get_file_size(const std::string& url);
int download_file(const std::string& url);
