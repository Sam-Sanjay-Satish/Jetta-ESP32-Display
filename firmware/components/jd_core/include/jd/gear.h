// DSG (02E / DQ250) gear, worked out from group 008: the DSG has no "engaged gear" value
// in D or S, but input speed / output speed is a fixed ratio in each gear.
// Ratios measured on this car on 2026-12-07 (tiptronic, gear confirmed by the DSG's own
// group 002): gear x final drive, at the differential.
#pragma once
#include "jd/decode.h"

// Overall ratio x 1000, gears 1-6 (medians of the 2026-12-07 capture).
#define JD_GEAR_RATIOS_X1000  { 14150, 8380, 5360, 3740, 2790, 2310 }
#define JD_GEAR_MIN_OUT_RPM   64    // output speed comes in 16 rpm steps: below 4 steps, too coarse
#define JD_GEAR_TOL_PERMILLE  60    // ratio tolerance, plus one output step of rounding
#define JD_GEAR_SHAFT_TOL_RPM 64    // shaft speeds come in 32 rpm steps

// Speeds in rpm x 10 (as decoded): input G182, shaft 1 G501 (gears 1/3/5), shaft 2 G502
// (gears 2/4/6), output. Returns 1-6, or 0 if unknown (stopped, crawling, clutch open,
// mid-shift: the gear's own shaft must turn at input speed).
int jd_gear_from_speeds(int32_t in10, int32_t shaft1_10, int32_t shaft2_10, int32_t out10);
// The same from decoded group 008 fields 1-4 (0 if any is missing).
int jd_gear_from_group_008(const jd_value_t f[JD_KWP_FIELDS]);
