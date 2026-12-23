#include "hash.h"
#include <iomanip>
#include <openssl/evp.h>
#include <sstream> 
#include <fstream>
#include <vector>

std::string sha256(const std::string& str) {
    EVP_MD_CTX* context = EVP_MD_CTX_new();
    const EVP_MD* md = EVP_sha256();
    unsigned char hash[EVP_MAX_MD_SIZE];
    unsigned int lengthOfHash = 0;

    EVP_DigestInit_ex(context, md, nullptr);
    EVP_DigestUpdate(context, str.c_str(), str.size());
    EVP_DigestFinal_ex(context, hash, &lengthOfHash);
    EVP_MD_CTX_free(context);

    std::stringstream ss;
    for (unsigned int i = 0; i < lengthOfHash; ++i) {
        ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
    }
    return ss.str();
}

std::string localhash(const std::string filename){
    std::fstream file(filename,std::ios::binary|std::ios::in|std::ios::ate);
    if(!file.is_open()){
        return "";
    }
    std::streamsize file_size = file.tellg();
    std::string res = std::to_string(file_size) + ":";
    std::vector<char> buff(65536);
    std::streamsize BLOCK_SIZE = 65536;
    file.seekg(0);
    file.read(buff.data(),BLOCK_SIZE);
    if(file.gcount()<BLOCK_SIZE)return "";
    res.append(buff.data(),BLOCK_SIZE);
    file.seekg((file_size / 2) - 32768,std::ios::beg);
    file.read(buff.data(),BLOCK_SIZE);
    if(file.gcount()<BLOCK_SIZE)return "";
    res.append(buff.data(),BLOCK_SIZE);
    file.seekg(-BLOCK_SIZE,std::ios::end);
    file.read(buff.data(),BLOCK_SIZE);
    if(file.gcount()<BLOCK_SIZE)return "";
    res.append(buff.data(),BLOCK_SIZE);
    return sha256(res);
}