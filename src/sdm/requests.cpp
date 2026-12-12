#include <iostream> 
#include <string>
#include <fstream>
#include <vector>
#include "requests.h"


//dump chunks to buff. 
static size_t write_cb(void* data, size_t size, size_t nmemb, void* userp) {
    size_t total = size * nmemb;
    static_cast<std::string*>(userp)->append(static_cast<char*>(data), total);
    return total;
}

static size_t down(void* data, size_t size, size_t nmemb, void* userp) {
    size_t total = size * nmemb;
    static_cast<std::fstream *>(userp)->write(static_cast<const char*>(data), total);
    return static_cast<std::fstream *>(userp)->good()!=1 ? 0 : total;;
}

curl_off_t get_file_size(const std::string& url) {
    curl_global_init(CURL_GLOBAL_ALL);     
    //enable basic features across all platfroms could use CURL_GLOBAL_WINDOWS smtg
    CURL* curl = curl_easy_init();  //curl object or pointer or whatevefr.
    std::string buf;
    curl_off_t file_size =0;    
    if (curl) {
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());  // url for the dns ig 
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);  // handle redirection, L to convert 1 to long. 
        // curl_easy_setopt(curl, CURLOPT_RANGE, "0-99");       // the range I want to parse from the server
        curl_easy_setopt(curl,CURLOPT_NOBODY,1L);
        curl_easy_setopt(curl, CURLOPT_HEADERFUNCTION, write_cb);  //call the write fxn here write cb, when a chunk is recieved
        curl_easy_setopt(curl, CURLOPT_HEADERDATA, &buf);  //give write fxn a place to write the data here (&buf)

        CURLcode res = curl_easy_perform(curl);  // blcoking call, till the transfer is done. 
        long status = 0;
        
        curl_easy_getinfo(curl,CURLINFO_CONTENT_LENGTH_DOWNLOAD_T,&file_size);

        if (file_size < 0) {
            std::cout << "File size unknown (no Content-Length header)\n";
            file_size = -1;  // Indicate that the file size is unknown        
        } 
        curl_easy_cleanup(curl);  //clear the curl pointer 
    }
    curl_global_cleanup();  // cleanup the initial init (reverse order of operations)
    return file_size;
}

int download_file(const std::string& url) {
    curl_global_init(CURL_GLOBAL_ALL);
    CURL* curl = curl_easy_init();
    std::fstream opf("name.dat", std::ios::out | std::ios::binary);

    if (curl) {
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, down);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &opf);

        curl_off_t status = get_file_size(url);
        curl_off_t file_size = 0;

        CURLcode res = curl_easy_perform(curl);
        if(res!=CURLcode::CURLE_OK) {
            std::cerr << "Error: " << curl_easy_strerror(res) << std::endl;
            curl_easy_cleanup(curl);
            curl_global_cleanup();
            return -1;
        }

        if(curl_easy_getinfo(curl, CURLINFO_CONTENT_LENGTH_DOWNLOAD_T, &file_size) == CURLE_OK && file_size > 0){
            if(status != file_size) {
                std::cerr << "Error: Downloaded file size does not match expected size." << std::endl;
                curl_easy_cleanup(curl);
                curl_global_cleanup();
                return -1;
            }
            else
                std::cout << "Downloaded file size matches expected size: " << file_size << " bytes." << std::endl;
        }

        curl_easy_cleanup(curl);
    }
    curl_global_cleanup();
    return 0;
}

