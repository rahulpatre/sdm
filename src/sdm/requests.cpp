#include <iostream> 
#include <string>
#include <fstream>
#include <vector>
#include <unistd.h>
#include <fcntl.h>  // didnt need it here yet, used in main. 
#include <algorithm>
#include "requests.h"
#include "hash.h"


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
    return file_size;
}

int download_file(const ProbeResult& result) {
    CURL* curl = curl_easy_init();
    std::fstream opf(result.filename, std::ios::out | std::ios::binary);

    if (!opf.is_open()) {
        std::cerr << "Error: Could not open file " << result.filename << std::endl;
        if (curl) curl_easy_cleanup(curl);
        return -1;
    }
    
    if (curl) {
        curl_easy_setopt(curl, CURLOPT_URL, result.effective_url.c_str());
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, down);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &opf);

        curl_off_t status = result.file_size;
        curl_off_t file_size = 0;

        CURLcode res = curl_easy_perform(curl);
        if(res!=CURLcode::CURLE_OK) {
            std::cerr << "Error: " << curl_easy_strerror(res) << std::endl;
            curl_easy_cleanup(curl);
            return -1;
        }

        if(curl_easy_getinfo(curl, CURLINFO_SIZE_DOWNLOAD_T, &file_size) == CURLE_OK && file_size > 0){
            if(status ==-1){
                std::cout << "Downloaded file size: " << file_size << " bytes." << std::endl;
            }
            else if(status != file_size) {
                std::cerr << "Error: Downloaded file size does not match expected size." << std::endl;
                curl_easy_cleanup(curl);
                return -1;
            }
            else
                std::cout << "Downloaded file size matches expected size: " << file_size << " bytes." << std::endl;
        }

        curl_easy_cleanup(curl);
        return 0;
    }
    return -1;
}



static std::string extract_filename(const std::string &url){
    size_t end = url.find_first_of("?#");
    std::string clean = (end == std::string::npos) ? url : url.substr(0, end);

    // Skip scheme and host so "https://example.com" does not yield "example.com"
    size_t scheme = clean.find("://");
    size_t host_start = (scheme == std::string::npos) ? 0 : scheme + 3;
    size_t path_start = clean.find('/', host_start);
    if (path_start == std::string::npos) return "download.bin";

    size_t last_slash = clean.rfind('/');
    std::string name = clean.substr(last_slash + 1);
    return name.empty() ? "download.bin" : name;
}

static std::string extract_header_filename(CURL* curl) {
    struct curl_header* h = nullptr;
    if (curl_easy_header(curl, "Content-Disposition", 0, CURLH_HEADER, -1, &h) != CURLHE_OK || !h || !h->value) {
        return "";
    }

    std::string cd = h->value; // e.g. attachment; filename="app-debug.apk" or attachment; filename=app-debug.apk
    size_t pos = cd.find("filename=");
    if (pos == std::string::npos) return "";

    pos += 9; // Skip past "filename="
    if (pos < cd.size() && cd[pos] == '"') {
        size_t end_quote = cd.find('"', pos + 1);
        return (end_quote != std::string::npos) ? cd.substr(pos + 1, end_quote - pos - 1) : "";
    }

    size_t end_semi = cd.find(';', pos);
    std::string name = (end_semi != std::string::npos) ? cd.substr(pos, end_semi - pos) : cd.substr(pos);

    // Trim trailing spaces if any
    while (!name.empty() && std::isspace(static_cast<unsigned char>(name.back()))) {
        name.pop_back();
    }
    return name;
}


struct ProbeResult probe_url(const std::string& url) {
    ProbeResult out;

    CURL* curl = curl_easy_init();
    if (!curl) {
        out.error = "curl_easy_init failed";
        return out;
    }

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_NOBODY, 1L);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_MAXREDIRS, 10L);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "sdm/0.1");

    CURLcode res = curl_easy_perform(curl);
    if (res != CURLE_OK) {
        out.error = curl_easy_strerror(res);
        curl_easy_cleanup(curl);
        return out;
    }

    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &out.http_status);

    char* eff = nullptr;
    if (curl_easy_getinfo(curl, CURLINFO_EFFECTIVE_URL, &eff) == CURLE_OK && eff) {
        out.effective_url = eff;
    } else {
        out.effective_url = url;
    }

    curl_off_t cl = -1;
    if (curl_easy_getinfo(curl, CURLINFO_CONTENT_LENGTH_DOWNLOAD_T, &cl) == CURLE_OK) {
        out.file_size = static_cast<int64_t>(cl);
    }

    struct curl_header* h = nullptr;
    if (curl_easy_header(curl, "Accept-Ranges", 0, CURLH_HEADER, -1, &h) == CURLHE_OK && h && h->value) {
        std::string val = h->value;
        std::transform(val.begin(), val.end(), val.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        out.accepts_ranges = (val.find("bytes") != std::string::npos);
    }
    
    out.filename = extract_header_filename(curl);
    if (out.filename.empty()) {
        out.filename = extract_filename(out.effective_url);
    }


    if (out.http_status == 200|| out.http_status == 206) {
        out.ok = true;
    } else {
        out.error = "HTTP " + std::to_string(out.http_status);
    }

    curl_easy_cleanup(curl);
    return out;

}



size_t new_write_cb(void* data, size_t size, size_t nmemb, void* userp) {
    size_t total = size * nmemb;
    ChunkContext* ctx = static_cast<ChunkContext*>(userp);
    const char* buff = static_cast<const char*>(data);
    size_t bytes_written =0;
    while(bytes_written < total) {
        ssize_t written = pwrite(ctx->fd, buff + bytes_written, total - bytes_written, ctx->start + bytes_written);
        if (written == -1) {
            perror("pwrite failed");
            return 0; // Return 0 to indicate an error to libcurl
        }
        bytes_written += written;
    }
    ctx->start += static_cast<off_t>(total); 
    return bytes_written;
}

void download_chunk(struct ChunkContext &ctx, struct ProbeResult &result){

    CURL * curl = curl_easy_init();
    if(!curl){
        std::cerr << "Error initializing curl." << std::endl;
        ctx.res = false;
        return;
    }
    curl_easy_setopt(curl,CURLOPT_URL,result.effective_url.c_str());
    curl_easy_setopt(curl,CURLOPT_WRITEFUNCTION,new_write_cb);
    curl_easy_setopt(curl,CURLOPT_WRITEDATA,&ctx);
    curl_off_t end_range = std::min(ctx.start + CHUNK_SIZE - 1, result.file_size - 1);
    std::string range = std::to_string(ctx.start) + "-" + std::to_string(end_range);
    curl_easy_setopt(curl, CURLOPT_RANGE, range.c_str());
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "sdm/0.1");


    CURLcode res = curl_easy_perform(curl);
    long http_status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_status);
    if(res != CURLE_OK || (http_status != 206 && http_status != 200)){  
        std::cerr <<curl_easy_strerror(res)<< std::endl;
        ctx.res = false;
        curl_easy_cleanup(curl);
        return;
    }
    ctx.res = true;
    curl_easy_cleanup(curl);
}

std::string getfileid(const ProbeResult &result){
    std::string res="";
    res += std::to_string(result.file_size) + ":";
    CURL * curl = curl_easy_init();
    if(!curl){
        std::cerr << "Error initializing curl." << std::endl;
        return "";
    }
    curl_easy_setopt(curl,CURLOPT_URL,result.effective_url.c_str());
    curl_easy_setopt(curl,CURLOPT_FOLLOWLOCATION,1L);
    curl_easy_setopt(curl,CURLOPT_WRITEFUNCTION,write_cb);
    curl_easy_setopt(curl,CURLOPT_WRITEDATA,&res);
    curl_easy_setopt(curl,CURLOPT_RANGE,"0-65535");
    
    long status = 0;

    CURLcode r = curl_easy_perform(curl);
    curl_easy_getinfo(curl,CURLINFO_RESPONSE_CODE,&status);
    if(r!=CURLE_OK||status!=206){
        std::cout<<"error id'ing file: switching to sdm-core"<<std::endl;
        curl_easy_cleanup(curl);
        return "";
    }
    int64_t st = (result.file_size / 2) - 32768;
    int64_t end = (result.file_size / 2) + 32767;
    std::string range = std::to_string(st) + "-" + std::to_string(end);
    curl_easy_setopt(curl,CURLOPT_RANGE, range.c_str());
    r = curl_easy_perform(curl);
    curl_easy_getinfo(curl,CURLINFO_RESPONSE_CODE,&status);
    if(r!=CURLE_OK||status!=206){
        std::cout<<"error id'ing file: switching to sdm-core"<<std::endl;
        curl_easy_cleanup(curl);
        return "";
    }


    st = result.file_size - 65536;
    end = result.file_size-1;
    range = std::to_string(st) + "-" + std::to_string(end);
    curl_easy_setopt(curl, CURLOPT_RANGE, range.c_str());
    r = curl_easy_perform(curl);

    curl_easy_getinfo(curl,CURLINFO_RESPONSE_CODE,&status);
    if(r!=CURLE_OK||status!=206){
        std::cout<<"error id'ing file: switching to sdm-core"<<std::endl;
        curl_easy_cleanup(curl);
        return "";
    }
    curl_easy_cleanup(curl);
    if(res.size()<3*65536)return "";
    return sha256(res);
}
