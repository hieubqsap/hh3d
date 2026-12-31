#pragma once
#include <string>
#include <vector>
#include "catalog.hpp"
namespace hh {
struct FetchResult { std::vector<Episode> episodes; std::string error; };
FetchResult fetchCatalog(const std::string& caFile);
}
