#pragma once
#include <string>
// Returns an empty message on normal exit. The caller owns the console.
std::string playVideo(const std::string& url, const std::string& caFile);
bool playerAvailable();
