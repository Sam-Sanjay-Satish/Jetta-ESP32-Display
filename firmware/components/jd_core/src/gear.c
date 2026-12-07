#include "jd/gear.h"

static const int32_t RATIOS[] = JD_GEAR_RATIOS_X1000;
#define GEARS ((int)(sizeof RATIOS / sizeof RATIOS[0]))

static int32_t abs32(int32_t v) { return v < 0 ? -v : v; }

int jd_gear_from_speeds(int32_t in10, int32_t shaft1_10, int32_t shaft2_10, int32_t out10)
{
    if (out10 < JD_GEAR_MIN_OUT_RPM * 10 || in10 <= 0) return 0;
    int32_t ratio = (int32_t)((int64_t)in10 * 1000 / out10);

    int best = 0;
    int64_t best_err = 0; // permille of the gear's ratio
    for (int g = 0; g < GEARS; g++) {
        int64_t err = (int64_t)abs32(ratio - RATIOS[g]) * 1000 / RATIOS[g];
        if (!best || err < best_err) { best = g + 1; best_err = err; }
    }
    // One output step (16 rpm) of rounding is a big share of a slow output speed.
    int64_t tol = JD_GEAR_TOL_PERMILLE + (int64_t)160 * 1000 / out10;
    if (best_err > tol) return 0;

    int32_t shaft = (best % 2) ? shaft1_10 : shaft2_10;
    if (abs32(shaft - in10) > JD_GEAR_SHAFT_TOL_RPM * 10) return 0;
    return best;
}

int jd_gear_from_group_008(const jd_value_t f[JD_KWP_FIELDS])
{
    for (int i = 0; i < 4; i++)
        if (!f[i].valid || f[i].unit != JD_UNIT_RPM || f[i].decimals != 1) return 0;
    return jd_gear_from_speeds(f[0].value, f[1].value, f[2].value, f[3].value);
}
