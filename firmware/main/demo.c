#include "demo.h"
#include <math.h>

static uint32_t s_rng = 12345;
static float    s_act = 1000.0f;   // actual boost follows specified with a lag
static float    s_egt = 180.0f;    // EGT follows load with a slower lag
static uint32_t s_last_ms;
static bool     s_started;

static float noise(float amp) // -amp .. +amp
{
    s_rng = s_rng * 1103515245u + 12345u;
    return amp * ((float)((s_rng >> 16) & 0x7FFF) / 16383.5f - 1.0f);
}

static float hump(float t, float from, float to) // 0 -> 1 -> 0 between from and to
{
    if (t <= from || t >= to) return 0.0f;
    float s = sinf(3.14159265f * (t - from) / (to - from));
    return s * s;
}

static void put(jd_store_t *s, jd_signal_t sig, float v, jd_unit_t unit, uint32_t now)
{
    s->r[sig] = (jd_reading_t){
        .value = { .value = (int32_t)lroundf(v * 10.0f), .decimals = 1, .unit = unit, .valid = true },
        .at = now, .seen = true,
    };
    s->updates++;
}

void demo_fill(jd_store_t *s, uint32_t now)
{
    float dt = s_started ? (float)(now - s_last_ms) / 1000.0f : 0.0f;
    s_started = true;
    s_last_ms = now;
    float t = (float)(now % DEMO_LOOP_MS) / 1000.0f;

    // Temperatures: warm-up curve, then a hot spell between 110 s and 165 s.
    float cool = 22.0f + 68.0f * (1.0f - expf(-t / 22.0f)) + 24.0f * hump(t, 110.0f, 165.0f);
    float dsg = 22.0f + 68.0f * (1.0f - expf(-t / 45.0f)) + 38.0f * hump(t, 105.0f, 170.0f); // past 120 when hot
    put(s, JD_SIG_COOLANT, cool + noise(0.2f), JD_UNIT_C, now);
    put(s, JD_SIG_DSG_TEMP, dsg + noise(0.2f), JD_UNIT_C, now);

    // Boost (mbar absolute, like the ECU; the screen subtracts the atmosphere): idle ~1010, a 3 s pull every 7 s to a target that varies.
    int pulse = (int)(t / 7.0f);
    float p = t - 7.0f * (float)pulse;
    float target = 1700.0f + (float)((pulse * 37) % 8) * 100.0f; // 1700..2400
    float spec = 1010.0f;
    if (p > 1.0f && p < 4.0f) spec = target - 150.0f * (p - 1.0f) / 3.0f; // tapers a bit at high rpm
    else if (p >= 4.0f && p < 4.5f) spec = 1010.0f + (target - 1160.0f) * (4.5f - p) * 2.0f;
    float goal = (pulse % 4 == 3 && spec > 1100.0f) ? spec - 0.3f * (spec - 1010.0f) : spec;
    float k = dt / 0.45f; // first-order lag, time constant 0.45 s (turbo spool)
    s_act += (goal - s_act) * (k > 1.0f ? 1.0f : k);
    put(s, JD_SIG_BOOST_SPEC, spec, JD_UNIT_MBAR, now);
    put(s, JD_SIG_BOOST_ACT, s_act + noise(12.0f), JD_UNIT_MBAR, now);
    put(s, JD_SIG_RPM, 820.0f + (spec - 1010.0f) * 1.4f + noise(8.0f), JD_UNIT_RPM, now);

    // DSG: parked for the first 6 s, then D; each pull shifts 2 -> 3 -> 4, cruising in 5.
    bool parked = t < 6.0f;
    int gear = parked ? 0 : p < 1.0f ? 5 : p < 2.0f ? 2 : p < 3.0f ? 3 : p < 4.5f ? 4 : 5;
    s->r[JD_SIG_SELECTOR] = (jd_reading_t){ .value = { .value = (' ' << 8) | (parked ? 'P' : 'D'), .valid = true },
                                            .at = now, .seen = true };
    s->r[JD_SIG_GEAR] = (jd_reading_t){ .value = { .value = gear, .valid = true }, .at = now, .seen = true };

    // EGT before turbo: ~180 C at idle, ~500 C on a pull, past 800 C in the hot spell.
    float egt_goal = 180.0f + 0.25f * (s_act - 1010.0f) + 320.0f * hump(t, 115.0f, 160.0f);
    float ke = dt / 1.5f;
    s_egt += (egt_goal - s_egt) * (ke > 1.0f ? 1.0f : ke);
    put(s, JD_SIG_EGT, s_egt + noise(1.0f), JD_UNIT_C, now);
}
