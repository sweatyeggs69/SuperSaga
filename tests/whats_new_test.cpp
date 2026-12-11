// Headless checks for the "What's new" notes: parsing WHATSNEW.md and picking unseen sections.
#include <cstdio>
#include <string>

#include "app/whats_new.h"

using namespace supersaga::whats_new;

static int failures = 0;
#define CHECK(cond)                                                                       \
    do {                                                                                  \
        if (!(cond)) {                                                                    \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                                   \
        }                                                                                 \
    } while (0)

static const char* kNotes =
    "# What's new\r\n"
    "\r\n"
    "Intro text that is not part of any version.\r\n"
    "\r\n"
    "## 1.10.0\r\n"
    "\r\n"
    "- Ten\r\n"
    "- Ten again\r\n"
    "\r\n"
    "## 1.9.0 (December 2026)\n"
    "- Nine\n"
    "## 1.8.0\n"
    "\n"
    "## 1.7.0\n"
    "- Seven\n";

int main() {
    CHECK(compare_versions("1.10.0", "1.9.2") > 0);
    CHECK(compare_versions("1.9.2", "1.10.0") < 0);
    CHECK(compare_versions("v1.8", "1.8.0") == 0);
    CHECK(compare_versions("1.8.0-beta", "1.8.0") == 0);

    auto all = parse(kNotes);
    CHECK(all.size() == 4);
    CHECK(all[0].version == "1.10.0" && all[0].body == "- Ten\n- Ten again");
    CHECK(all[1].version == "1.9.0" && all[1].body == "- Nine");
    CHECK(all[2].version == "1.8.0" && all[2].body.empty());

    // First launch with the popup: only the current version's notes.
    auto u = unseen(kNotes, "1.9.0", "");
    CHECK(u.size() == 1 && u[0].version == "1.9.0");
    // Skipped a few updates: everything since the last one seen, newest first, empty sections left out.
    u = unseen(kNotes, "1.10.0", "1.7.0");
    CHECK(u.size() == 2 && u[0].version == "1.10.0" && u[1].version == "1.9.0");
    // Already seen, or notes for a newer version than this build: nothing.
    CHECK(unseen(kNotes, "1.10.0", "1.10.0").empty());
    CHECK(unseen(kNotes, "1.7.0", "1.7.0").empty());
    // A version with no section (a patch release with no notes): nothing on first launch.
    CHECK(unseen(kNotes, "1.10.1", "").empty());
    CHECK(unseen(kNotes, "1.10.1", "1.9.0").size() == 1);

    if (failures) std::fprintf(stderr, "%d failure(s)\n", failures);
    else std::puts("whats_new: all checks passed");
    return failures ? 1 : 0;
}
