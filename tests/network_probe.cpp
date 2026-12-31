#include "network.hpp"
#include <curl/curl.h>
#include <iostream>
int main(int argc,char**argv) {
    if(curl_global_init(CURL_GLOBAL_DEFAULT)!=CURLE_OK)return 2;
    auto result=hh::fetchCatalog(argc>1?argv[1]:"");
    curl_global_cleanup();
    if(result.episodes.empty()){std::cerr<<result.error<<"\n";return 1;}
    std::cout<<"Found "<<result.episodes.size()<<" public episodes. Latest: "<<result.episodes.front().number<<"\n";
}
