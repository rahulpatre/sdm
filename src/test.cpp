#include <curl/curl.h>
#include <iostream>
#include <string>


//dump chunks to buff. 
static size_t write_cb(void* data, size_t size, size_t nmemb, void* userp) {
    size_t total = size * nmemb;
    static_cast<std::string*>(userp)->append(static_cast<char*>(data), total);
    return total;
}

int main() {
    curl_global_init(CURL_GLOBAL_ALL);     
    //enable basic features across all platfroms could use CURL_GLOBAL_WINDOWS smtg
    CURL* curl = curl_easy_init();  //curl object or pointer or whatevefr.
    std::string buf;

    if (curl) {
        curl_easy_setopt(curl, CURLOPT_URL, "https://github.com/rahulpatre/NetToggle/releases/download/v1.0.0.0/app-debug.apk");  // url for the dns ig 
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);  // handle redirection, L to convert 1 to long. 
        // curl_easy_setopt(curl, CURLOPT_RANGE, "0-99");       // the range I want to parse from the server
        curl_easy_setopt(curl,CURLOPT_NOBODY,1L);
        curl_easy_setopt(curl, CURLOPT_HEADERFUNCTION, write_cb);  //call the write fxn here write cb, when a chunk is recieved
        curl_easy_setopt(curl, CURLOPT_HEADERDATA, &buf);  //give write fxn a place to write the data here (&buf)

        CURLcode res = curl_easy_perform(curl);  // blcoking call, till the transfer is done. 
        long status = 0;
        curl_off_t file_size =0;
        curl_easy_getinfo(curl,CURLINFO_CONTENT_LENGTH_DOWNLOAD_T,&file_size);

        if (file_size > 0) {
            std::cout << "File size: " << file_size << " bytes\n";
        } 
        else if (file_size == 0) {
            std::cout << "File is empty (0 bytes)\n";
        } 
        else {
            std::cout << "File size unknown (no Content-Length header)\n";
        }
        curl_easy_cleanup(curl);  //clear the curl pointer 
    }
    curl_global_cleanup();  // cleanup the initial init (reverse order of operations)
}