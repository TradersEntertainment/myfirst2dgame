// test_chapter.cpp - the chapter loader (M1): the sample chapters load, every section and
// hour-light feature lands in the right structure, references resolve, and malformed data is
// reported with file:line:col and a JSON path instead of crashing.
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "m1_fixtures.h"
#include "st_catalog.h"
#include "st_chapter.h"
#include "st_rng.h"
#include "st_test.h"

using namespace st;

ST_TEST(chapter_samples_load) {
    for (const char* id : {"sandbox", "sandbox_hour", "calibration"}) {
        Chapter c;
        LoadResult r;
        const bool ok = m1::load_sample(id, c, &r);
        if (!ok) ::st_test::fail(__FILE__, __LINE__, std::string(id) + " failed to load:\n" + m1::joined(r.errors));
        ST_EXPECT_EQ(c.meta.id, std::string(id));
    }
}
