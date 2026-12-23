#include <iostream>
#include "requests.h"
#include <cstdint>
#include <fcntl.h>
#include <unistd.h>
#include <vector>
#include <thread>
#include <fstream>
#include "hash.h"
using namespace std;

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
    struct ProbeResult probe_result = probe_url(argv[1]);
    print_probe_result(probe_result);

    //let's decide the mode to downloaddepending on probe_reusult
    if(!probe_result.ok){
        cerr << "Error probing URL: " << probe_result.error << endl;
        return 1;
    }

    if(probe_result.effective_url.empty()){
        cerr << "Effective URL is empty. Cannot proceed with download." << endl;
        return 1;
    }

    if(probe_result.file_size < 4*65536){
        std::cout<<"file too small to chunk"<<std::endl;
        int i = download_file(probe_result);
        if(i==-1){
            cerr << "Error downloading file." << endl;
            return 1;
        }
        cout << "File downloaded successfully." << endl;
        curl_global_cleanup();  
        return 0;
    }

    if(!probe_result.accepts_ranges|| probe_result.file_size <= 0){
        cerr << "Server does not support byte ranges. Downloading in a single request." << endl;
        int i = download_file(probe_result);
        if(i==-1){
            cerr << "Error downloading file." << endl;
            return 1;
        }
        cout << "File downloaded successfully." << endl;
        curl_global_cleanup();  
        return 0;
    }

    std::string id = getfileid(probe_result);
    if(id==""){
        std::cout<<"id'ing file failed, downloading using core-sdm"<<std::endl;
    }
    cout<<"server cal id:"<<id<<endl;


    //open and prealloc the file to the expected size if known
    int fd = open(probe_result.filename.c_str(), O_RDWR | O_CREAT | O_TRUNC, 0644);
    if (fd == -1) {
        perror("open failed");
        return 1;
    }
    if (ftruncate(fd, probe_result.file_size) == -1) {
        perror("ftruncate failed");
        close(fd);
        return 1;
    }

    //chunkcontext array
    size_t n = (probe_result.file_size + CHUNK_SIZE - 1) / CHUNK_SIZE; 
    std::vector<ChunkContext> contexts;

    for(int i = 0; i < n; i++){
        ChunkContext ctx;
        ctx.fd = fd;
        ctx.start = i * CHUNK_SIZE;
        contexts.push_back(ctx);
    }


    //download each chunk
    std::vector<std::thread> workers;
    size_t thread_count = std::min(static_cast<size_t>(num_threads), contexts.size());
    workers.reserve(thread_count);
    auto start_time = chrono::steady_clock::now();
    int percent =0;
    for (size_t i = 0; i < thread_count; i++) {
        cout << "\rProgress: " << percent << "%" << std::flush;
        workers.emplace_back([&,i]{
            for(size_t idx = i; idx<contexts.size();idx+=thread_count){
                download_chunk(contexts[idx], probe_result);
                percent += 100 / contexts.size();
                cout << "\rProgress: " << percent << "%" << std::flush;
            }
        });
    }

    for (auto& worker : workers) {
        worker.join();
    }

    //check if all chunks were downloaded successfully
    for (const auto& ctx : contexts) {
        if (!ctx.res) {
            cerr << "Error downloading chunk starting at byte " << ctx.start << endl;
            close(fd);
            curl_global_cleanup();
            return 1;
        }
    }  
    double time = std::chrono::duration<double>(std::chrono::steady_clock::now() - start_time).count();
    //file downloaded successfully
    cout << "File downloaded successfully." << endl;
    cout << "Total time taken: " << time << " seconds." << endl;
    cout<< "Average speed: " << (probe_result.file_size / 1024.0 / 1024.0) / time << " MB/s" << endl;


    curl_global_cleanup();  // cleanup the initial init (reverse order of operations)
    close(fd);
    std::string localid = localhash(probe_result.filename);
    std::cout<<localid<<endl;
    cout<<"id match:"<<(localid == id)<<std::endl;
    return 0;
}

// file hash function.
// local id calculator.