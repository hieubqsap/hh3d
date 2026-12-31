#include <switch.h>
#include <curl/curl.h>
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <string>
#include <sys/stat.h>
#include "catalog.hpp"
#include "network.hpp"
#include "player.hpp"

namespace {
const std::string folder="sdmc:/switch/hh3dnx/";
const std::string ca=folder+"cacert.pem";
const std::string cache=folder+"catalog.txt";
const std::string sources=folder+"sources.tsv";
const std::string recent=folder+"recent.txt";
std::string keyboard(const char* header) {
    SwkbdConfig kbd{};
    if(R_FAILED(swkbdCreate(&kbd,0)))return {};
    swkbdConfigMakePresetDefault(&kbd);
    swkbdConfigSetHeaderText(&kbd,header);
    char buf[2049]{};
    auto rc=swkbdShow(&kbd,buf,sizeof(buf));
    swkbdClose(&kbd);
    return R_SUCCEEDED(rc)?std::string(buf):std::string{};
}
void saveCache(const std::vector<hh::Episode>& ep) {
    std::ofstream f(cache+".tmp",std::ios::trunc);
    for(const auto& e:ep)f<<e.number<<"\n";
    f.close();
    if(f)std::rename((cache+".tmp").c_str(),cache.c_str());
}
void draw(const std::vector<hh::Episode>& ep,size_t sel,const std::map<int,std::string>& urls,
          const std::string& origin,const std::string& status,int last) {
    consoleClear();
    printf("\x1b[36mHH3D NX  /  0.1\x1b[0m      %s\n",playerAvailable()?"MPV EXPERIMENTAL":"CATALOG EDITION");
    printf("=====================================================================\n");
    printf("\n\x1b[1mMUC THAN KY\x1b[0m    Mu Shen Ji  |  2024  |  Viet Sub metadata\n");
    printf("%zu episodes  |  %s  |  Last selected: %d\n",ep.size(),origin.c_str(),last);
    printf("\nCHON TAP     * = configured HTTPS media source\n\n");
    const size_t start=(sel/30)*30;
    for(size_t i=start;i<std::min(start+30,ep.size());++i) {
        if(i==sel)printf("\x1b[46;30m");
        else printf("\x1b[37m");
        printf(" %c%03d%c ",i==sel?'>':' ',ep[i].number,urls.count(ep[i].number)?'*':' ');
        printf("\x1b[0m");
        if((i-start)%6==5)printf("\n");
    }
    printf("\n\nSelected: Tap %d\n",ep[sel].number);
    printf("Source: %s\n",urls.count(ep[sel].number)?"Configured by user":"Not configured");
    printf("Page %zu/%zu\n",sel/30+1,(ep.size()+29)/30);
    printf("\n\x1b[33m%s\x1b[0m\n",status.c_str());
    printf("\nA Play   X Enter HTTPS URL   Y Refresh   L/R Page\n");
    printf("D-pad Navigate   ZR Jump episode   B/+ Exit\n");
    printf("Player: A Pause  Left/Right Seek  Up/Down Volume  B Back\n");
}
}
int main() {
    consoleInit(nullptr);
    mkdir("sdmc:/switch",0777);mkdir(folder.c_str(),0777);
    const bool socketOk=R_SUCCEEDED(socketInitializeDefault());
    const bool curlOk=socketOk && curl_global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK;
    padConfigureInput(1,HidNpadStyleSet_NpadStandard);
    PadState pad;padInitializeDefault(&pad);
    std::ifstream cached(cache); auto ep=hh::readCache(cached);
    std::string origin=ep.empty()?"offline snapshot":"local cache";
    if(ep.empty())ep=hh::snapshot();
    std::ifstream sourceFile(sources);auto urls=hh::readSources(sourceFile);
    int last=0;std::ifstream lastFile(recent);lastFile>>last;
    size_t sel=0;
    for(size_t i=0;i<ep.size();++i)if(ep[i].number==last)sel=i;
    std::string status="Y: refresh catalog. A: play authorized source.";
    bool dirty=true;
    while(appletMainLoop()) {
        if(dirty){draw(ep,sel,urls,origin,status,last);dirty=false;}
        consoleUpdate(nullptr);
        padUpdate(&pad);auto k=padGetButtonsDown(&pad);
        if(k&(HidNpadButton_B|HidNpadButton_Plus))break;
        if(!k)continue;
        dirty=true;
        if(k&HidNpadButton_Left){if(sel>0)--sel;}
        if(k&HidNpadButton_Right)sel=std::min(sel+1,ep.size()-1);
        if(k&HidNpadButton_Up){if(sel>=6)sel-=6;}
        if(k&HidNpadButton_Down)sel=std::min(sel+6,ep.size()-1);
        if(k&HidNpadButton_L)sel=sel>=30?sel-30:0;
        if(k&HidNpadButton_R)sel=std::min(sel+30,ep.size()-1);
        if(k&HidNpadButton_ZR) {
            auto n=hh::parseNumber(keyboard("Episode number"));
            auto it=std::find_if(ep.begin(),ep.end(),[&](const auto& e){return e.number==n;});
            if(it!=ep.end())sel=it-ep.begin();else status="Episode not found or canceled.";
        }
        if(k&HidNpadButton_Y) {
            status="Refreshing public catalog (up to 12 sec)...";
            draw(ep,sel,urls,origin,status,last);consoleUpdate(nullptr);
            int current=ep[sel].number;
            auto result=curlOk?hh::fetchCatalog(ca):hh::FetchResult{{},"Network init failed."};
            if(result.episodes.empty())status="Refresh failed: "+result.error;
            else {ep=std::move(result.episodes);saveCache(ep);origin="live catalog";sel=0;
                for(size_t i=0;i<ep.size();++i)if(ep[i].number==current)sel=i;
                status="Catalog updated.";
            }
        }
        if(k&HidNpadButton_X) {
            auto url=keyboard("Authorized HTTPS media URL (MP4/HLS)");
            if(hh::validMediaUrl(url)){urls[ep[sel].number]=url;status="Source set for this session.";}
            else status="No valid HTTPS media URL entered.";
        }
        if(k&HidNpadButton_A) {
            int n=ep[sel].number;last=n;
            {std::ofstream f(recent,std::ios::trunc);f<<last<<"\n";}
            auto it=urls.find(n);
            if(it==urls.end())status="No authorized URL. Press X or edit sources.tsv.";
            else if(!curlOk)status="Network unavailable.";
            else {
                status="Starting playback. A pause, B return.";
                draw(ep,sel,urls,origin,status,last);consoleUpdate(nullptr);
                auto err=playVideo(it->second,ca);
                status=err.empty()?"Playback ended.":err;
            }
        }
    }
    if(curlOk)curl_global_cleanup();
    if(socketOk)socketExit();
    consoleExit(nullptr);
    return 0;
}
