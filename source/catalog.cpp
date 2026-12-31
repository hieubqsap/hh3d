#include "catalog.hpp"
#include <algorithm>
#include <cctype>
#include <set>

namespace hh {
int parseNumber(const std::string& s) {
    if(s.empty() || s.size()>4) return 0;
    int n=0;
    for(unsigned char c:s) { if(c<'0'||c>'9') return 0; n=n*10+c-'0'; }
    return n;
}
std::string episodePage(int n) {
    return "https://hoathinh3d.si/xem-phim-muc-than-ky/tap-"+std::to_string(n)+"-sv1.html";
}
static std::vector<Episode> fromSet(const std::set<int,std::greater<int>>& nums) {
    std::vector<Episode> v;
    for(int n:nums) v.push_back({n,episodePage(n)});
    return v;
}
std::vector<Episode> parseCatalog(const std::string& html) {
    if(html.size()>4*1024*1024) return {};
    // Small bounded HTML anchor scanner. Handles quoted attributes, ignores comments
    // and script/style blocks; never executes JS or follows episode pages.
    std::set<int,std::greater<int>> nums;
    std::string lower=html;
    for(char& c:lower) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    const std::string host="https://hoathinh3d.si";
    const std::string prefix="/xem-phim-muc-than-ky/tap-", suffix="-sv1.html";
    auto ws=[](char c){return std::isspace(static_cast<unsigned char>(c))!=0;};
    size_t p=0;
    while((p=lower.find('<',p))!=std::string::npos) {
        if(lower.compare(p,4,"<!--")==0) {
            auto e=lower.find("-->",p+4); if(e==std::string::npos)break;
            p=e+3;continue;
        }
        bool script=lower.compare(p,7,"<script")==0;
        bool style=lower.compare(p,6,"<style")==0;
        if(script||style) {
            auto e=lower.find(script?"</script":"</style",p+1);
            if(e==std::string::npos)break;
            p=e+2;continue;
        }
        if(p+2>=lower.size()||lower[p+1]!='a'||!ws(lower[p+2])){++p;continue;}
        size_t i=p+2;
        while(i<lower.size() && lower[i]!='>' && i-p<=8192) {
            while(i<lower.size() && ws(lower[i]))++i;
            if(i>=lower.size()||lower[i]=='>')break;
            size_t nameStart=i;
            while(i<lower.size()&&!ws(lower[i])&&lower[i]!='='&&lower[i]!='>')++i;
            std::string name=lower.substr(nameStart,i-nameStart);
            while(i<lower.size()&&ws(lower[i]))++i;
            if(i>=lower.size()||lower[i]!='=')continue;
            ++i;while(i<lower.size()&&ws(lower[i]))++i;
            if(i>=lower.size())break;
            if(lower[i]!='\''&&lower[i]!='"') {
                while(i<lower.size()&&!ws(lower[i])&&lower[i]!='>')++i;
                continue;
            }
            char quote=lower[i++]; auto end=html.find(quote,i);
            if(end==std::string::npos){i=lower.size();break;}
            if(name=="href" && end-i<256) {
                auto link=html.substr(i,end-i);
                if(link.compare(0,host.size(),host)==0)link.erase(0,host.size());
                if(link.size()>prefix.size()+suffix.size() &&
                   link.compare(0,prefix.size(),prefix)==0 &&
                   link.compare(link.size()-suffix.size(),suffix.size(),suffix)==0) {
                    int n=parseNumber(link.substr(prefix.size(),link.size()-prefix.size()-suffix.size()));
                    if(n>0 && host+link==episodePage(n))nums.insert(n);
                }
            }
            i=end+1;
        }
        p=std::max(i,p+1);
    }
    return fromSet(nums);
}
std::vector<Episode> snapshot() {
    // Public catalog snapshot viewed 2026-12-31; not a live availability claim.
    std::set<int,std::greater<int>> nums;
    for(int n=1;n<=115;++n) nums.insert(n);
    return fromSet(nums);
}
std::vector<Episode> readCache(std::istream& in) {
    std::set<int,std::greater<int>> nums;
    std::string line;
    while(std::getline(in,line)) {
        if(!line.empty() && line.back()=='\r') line.pop_back();
        int n=parseNumber(line); if(n) nums.insert(n);
    }
    return fromSet(nums);
}
bool validMediaUrl(const std::string& url) {
    if(url.size()>2048 || url.compare(0,8,"https://")!=0) return false;
    for(unsigned char c:url) if(c<=32 || c>=127 || c=='\\') return false;
    auto end=url.find_first_of("/?#",8);
    if(end==std::string::npos || end==8 || url[end]!='/') return false;
    const auto host=url.substr(8,end-8);
    if(host.find('@')!=std::string::npos || host.front()=='.' || host.back()=='.') return false;
    // ASCII DNS names / IPv4 and optional port. No credentials, IPv6 or local schemes.
    for(unsigned char c:host) if(!std::isalnum(c) && c!='.' && c!='-' && c!=':') return false;
    auto colon=host.find(':');
    if(colon!=std::string::npos) {
        auto port=host.substr(colon+1);
        if(colon==0 || port.empty() || port.size()>5) return false;
        int p=0;
        for(char c:port) { if(c<'0'||c>'9')return false; p=p*10+c-'0'; }
        if(p==0||p>65535)return false;
    }
    return true;
}
std::map<int,std::string> readSources(std::istream& in) {
    std::map<int,std::string> values;
    std::string line;
    while(std::getline(in,line)) {
        if(!line.empty() && line.back()=='\r') line.pop_back();
        auto tab=line.find('\t');
        if(tab==std::string::npos) continue;
        auto n=parseNumber(line.substr(0,tab)); auto url=line.substr(tab+1);
        if(n && validMediaUrl(url)) values[n]=url;
    }
    return values;
}
}
