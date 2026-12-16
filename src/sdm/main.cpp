#include <iostream>
#include "requests.h"
#include <cstdint>
#include <fcntl.h>
#include <unistd.h>
#include <vector>
#include <thread>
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
    int n = (probe_result.file_size + CHUNK_SIZE - 1) / CHUNK_SIZE; 
    std::vector<ChunkContext> contexts;

    for(int i = 0; i < n; i++){
        ChunkContext ctx;
        ctx.fd = fd;
        ctx.start = i * CHUNK_SIZE;
        contexts.push_back(ctx);
    }


    //download each chunk
    std::vector<std::thread> workers;
    workers.reserve(num_threads);
    for (size_t i = 0; i < num_threads; i++) {
        workers.emplace_back(download_chunk, std::ref(contexts[i]), std::ref(probe_result));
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

    //file downloaded successfully
    cout << "File downloaded successfully." << endl;


    curl_global_cleanup();  // cleanup the initial init (reverse order of operations)
    close(fd);
    return 0;
}