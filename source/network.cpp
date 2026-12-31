#include "network.hpp"
#include <curl/curl.h>
#include <fstream>
#include <limits>
namespace hh {
static size_t writeBuffer(char* p,size_t size,size_t nmemb,void* user) {
    auto& data=*static_cast<std::string*>(user);
    constexpr size_t limit=4*1024*1024;
    if(size && nmemb>limit/size) return 0;
    size_t n=size*nmemb;
    if(n>limit-data.size()) return 0;
    try { data.append(p,n); } catch (...) { return 0; }
    return n;
}
FetchResult fetchCatalog(const std::string& caFile) {
    if(!caFile.empty() && !std::ifstream(caFile).good()) return {{}, "Missing CA bundle. See README."};
    CURL* curl=curl_easy_init();
    if(!curl) return {{}, "curl init failed"};
    std::string html;
    curl_easy_setopt(curl,CURLOPT_URL,page);
    curl_easy_setopt(curl,CURLOPT_USERAGENT,"HH3D-NX/0.1 catalog client");
    curl_easy_setopt(curl,CURLOPT_FOLLOWLOCATION,0L);
    curl_easy_setopt(curl,CURLOPT_CONNECTTIMEOUT,5L);
    curl_easy_setopt(curl,CURLOPT_TIMEOUT,12L);
    curl_easy_setopt(curl,CURLOPT_NOSIGNAL,1L);
    curl_easy_setopt(curl,CURLOPT_SSL_VERIFYPEER,1L);
    curl_easy_setopt(curl,CURLOPT_SSL_VERIFYHOST,2L);
    curl_easy_setopt(curl,CURLOPT_ACCEPT_ENCODING,"");
    if(!caFile.empty()) curl_easy_setopt(curl,CURLOPT_CAINFO,caFile.c_str());
    curl_easy_setopt(curl,CURLOPT_WRITEFUNCTION,writeBuffer);
    curl_easy_setopt(curl,CURLOPT_WRITEDATA,&html);
    CURLcode err=curl_easy_perform(curl);
    long status=0; curl_easy_getinfo(curl,CURLINFO_RESPONSE_CODE,&status);
    curl_easy_cleanup(curl);
    if(err!=CURLE_OK) return {{},curl_easy_strerror(err)};
    if(status!=200) return {{}, "HTTP "+std::to_string(status)};
    auto found=parseCatalog(html);
    if(found.empty()) return {{}, "No public episodes found; catalog may have changed."};
    return {std::move(found),{}};
}
}
