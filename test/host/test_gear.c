// DSG gear from group 008 shaft speeds. Samples are real replies from the 2026-12-07
// capture (macvagdiag local/captures), taken while the driver held each gear in tiptronic,
// so the DSG itself said which gear it was in.
#include "jd/decode.h"
#include "jd/gear.h"
#include "test_util.h"

void setUp(void) {}
void tearDown(void) {}

// Decodes a `61 08 ...` reply the way the store does and returns the gear.
static int gear_of(const char *hex)
{
    uint8_t m[14];
    TEST_ASSERT_EQUAL(14, hex_bytes(hex, m, sizeof m));
    jd_value_t f[JD_KWP_FIELDS];
    TEST_ASSERT_TRUE(jd_kwp_parse_group(m, sizeof m, 0x08, f));
    return jd_gear_from_group_008(f);
}

static void test_every_gear_from_capture(void)
{
    TEST_ASSERT_EQUAL(1, gear_of("61 08 01 a0 65 01 a0 64 01 a0 3b 01 50 0e")); // ratio 14.43
    TEST_ASSERT_EQUAL(2, gear_of("61 08 01 a0 54 01 a0 35 01 a0 54 01 50 14")); // 8.40
    TEST_ASSERT_EQUAL(3, gear_of("61 08 01 a0 3d 01 a0 3c 01 a0 2a 01 50 17")); // 5.30
    TEST_ASSERT_EQUAL(3, gear_of("61 08 01 a0 36 01 a0 36 01 a0 25 01 50 14")); // 5.40
    TEST_ASSERT_EQUAL(4, gear_of("61 08 01 a0 3c 01 a0 2d 01 a0 3c 01 50 20")); // 3.75
    TEST_ASSERT_EQUAL(5, gear_of("61 08 01 a0 32 01 a0 32 01 a0 29 01 50 24")); // 2.78
    TEST_ASSERT_EQUAL(6, gear_of("61 08 01 a0 35 01 a0 35 01 a0 35 01 50 2e")); // 2.30
}

static void test_stopped_or_too_slow_is_unknown(void)
{
    // Parked: output 0. Crawling: output 3 x 16 rpm, too coarse to tell gears apart.
    TEST_ASSERT_EQUAL(0, gear_of("61 08 01 a0 1a 01 a0 00 01 a0 00 01 50 00"));
    TEST_ASSERT_EQUAL(0, gear_of("61 08 01 a0 1a 01 a0 13 01 a0 0b 01 50 03"));
}

static void test_clutch_open_is_unknown(void)
{
    // The ratio fits 2nd, but neither shaft turns at engine speed: clutches open / slipping.
    TEST_ASSERT_EQUAL(0, gear_of("61 08 01 a0 54 01 a0 30 01 a0 40 01 50 14"));
}

static void test_wrong_shaft_is_unknown(void)
{
    // Ratio of 4th (an even gear, shaft 2), but only shaft 1 turns at engine speed: mid-shift.
    TEST_ASSERT_EQUAL(0, gear_of("61 08 01 a0 3c 01 a0 3c 01 a0 2d 01 50 20"));
}

static void test_ratio_between_gears_is_unknown(void)
{
    // 4.5 is between 3rd (5.36) and 4th (3.74), well outside both tolerances.
    TEST_ASSERT_EQUAL(0, jd_gear_from_speeds(18000, 18000, 18000, 4000));
}

static void test_missing_values_are_unknown(void)
{
    jd_value_t f[JD_KWP_FIELDS] = { 0 }; // formula not decoded: valid = false
    TEST_ASSERT_EQUAL(0, jd_gear_from_group_008(f));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_every_gear_from_capture);
    RUN_TEST(test_stopped_or_too_slow_is_unknown);
    RUN_TEST(test_clutch_open_is_unknown);
    RUN_TEST(test_wrong_shaft_is_unknown);
    RUN_TEST(test_ratio_between_gears_is_unknown);
    RUN_TEST(test_missing_values_are_unknown);
    return UNITY_END();
}
