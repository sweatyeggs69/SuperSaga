#pragma once
// "What's new" notes: WHATSNEW.md is compiled in, and the launcher shows the sections a player
// has not seen yet, once, after an update.

#include <string>
#include <string_view>
#include <vector>

namespace supersaga::whats_new {

struct Section {
    std::string version;  // "1.8.0"
    std::string body;     // the lines under the "## 1.8.0" heading, blank lines trimmed
};

// Every "## X.Y.Z" section of a WHATSNEW.md text, in file order.
std::vector<Section> parse(std::string_view text);

// The sections newer than `seen` and no newer than `current`, newest first. With no `seen`
// (first launch of a version that has this popup), only the section for `current`.
std::vector<Section> unseen(std::string_view text, std::string_view current, std::string_view seen);

// -1, 0 or 1 like strcmp, comparing dotted version numbers ("1.10.0" > "1.9.2").
int compare_versions(std::string_view a, std::string_view b);

}  // namespace supersaga::whats_new
