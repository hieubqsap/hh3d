#pragma once
#include <string>
#include <vector>
#include <map>
#include <istream>
namespace hh {
inline constexpr const char* page = "https://hoathinh3d.si/muc-than-ky";
struct Episode { int number; std::string pageUrl; };
std::vector<Episode> parseCatalog(const std::string& html);
std::vector<Episode> snapshot();
std::vector<Episode> readCache(std::istream& in);
std::string episodePage(int number);
bool validMediaUrl(const std::string& url);
std::map<int,std::string> readSources(std::istream& in);
int parseNumber(const std::string& s);
}
