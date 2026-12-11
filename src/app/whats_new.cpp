#include "app/whats_new.h"

#include <algorithm>
#include <cctype>

namespace supersaga::whats_new {

namespace {

std::string_view trim(std::string_view s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.remove_prefix(1);
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.remove_suffix(1);
    return s;
}

std::vector<long> numbers(std::string_view v) {
    if (!v.empty() && (v.front() == 'v' || v.front() == 'V')) v.remove_prefix(1);
    std::vector<long> out;
    long n = 0;
    bool any = false;
    for (char c : v) {
        if (std::isdigit(static_cast<unsigned char>(c))) {
            n = n * 10 + (c - '0');
            any = true;
        } else if (c == '.') {
            out.push_back(n);
            n = 0;
            any = false;
        } else {
            break;  // "1.8.0-beta": stop at the suffix
        }
    }
    if (any || !out.empty()) out.push_back(n);
    return out;
}

}  // namespace

int compare_versions(std::string_view a, std::string_view b) {
    std::vector<long> x = numbers(a), y = numbers(b);
    const size_t n = std::max(x.size(), y.size());
    x.resize(n, 0);
    y.resize(n, 0);
    for (size_t i = 0; i < n; ++i)
        if (x[i] != y[i]) return x[i] < y[i] ? -1 : 1;
    return 0;
}

std::vector<Section> parse(std::string_view text) {
    std::vector<Section> out;
    Section* cur = nullptr;
    while (!text.empty()) {
        size_t nl = text.find('\n');
        std::string_view line = text.substr(0, nl);
        text = nl == std::string_view::npos ? std::string_view() : text.substr(nl + 1);
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        if (line.size() > 3 && line.substr(0, 3) == "## ") {
            std::string_view v = trim(line.substr(3));
            v = v.substr(0, v.find(' '));
            out.push_back({std::string(v), {}});
            cur = &out.back();
        } else if (line.size() > 2 && line.substr(0, 2) == "# ") {
            cur = nullptr;  // the file's title
        } else if (cur) {
            cur->body += line;
            cur->body += '\n';
        }
    }
    for (Section& s : out) s.body = std::string(trim(s.body));
    out.erase(std::remove_if(out.begin(), out.end(), [](const Section& s) { return numbers(s.version).empty(); }),
              out.end());
    return out;
}

std::vector<Section> unseen(std::string_view text, std::string_view current, std::string_view seen) {
    std::vector<Section> out;
    for (Section& s : parse(text)) {
        if (s.body.empty() || compare_versions(s.version, current) > 0) continue;
        if (seen.empty() ? compare_versions(s.version, current) == 0 : compare_versions(s.version, seen) > 0)
            out.push_back(std::move(s));
    }
    std::stable_sort(out.begin(), out.end(),
                     [](const Section& a, const Section& b) { return compare_versions(a.version, b.version) > 0; });
    return out;
}

}  // namespace supersaga::whats_new
