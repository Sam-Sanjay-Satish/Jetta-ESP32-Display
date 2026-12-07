// Latest value of each signal, fed from any decoded ECU reply (ours or overheard).
#pragma once
#include <stddef.h>
#include "jd/decode.h"

typedef enum {
    JD_SIG_EGT = 0,   // exhaust gas temperature before turbo
    JD_SIG_COOLANT,
    JD_SIG_RPM,
    JD_SIG_BOOST_SPEC, // group 011 field 2, mbar absolute
    JD_SIG_BOOST_ACT,  // group 011 field 3, mbar absolute
    JD_SIG_DSG_TEMP,   // DSG group 019 field 3, clutch oil G509 (replaces engine oil: the car has none)
    JD_SIG_GEAR,       // DSG group 008, worked out (jd/gear.h): 1-6, 0 = unknown
    JD_SIG_SELECTOR,   // DSG group 002 field 1, lever: two characters, first in the high byte (" D", "TT")
    JD_SIG_COUNT
} jd_signal_t;

// Who sent a reply. Group numbers mean different things in each module.
typedef enum {
    JD_MOD_ENGINE = 0, // also: not known (the passive decoder before it has seen a channel setup)
    JD_MOD_DSG,
    JD_MOD_OTHER,      // e.g. the gateway VCDS opens for identification: nothing we decode
} jd_module_t;

#define JD_STORE_STALE_MS      3000   // older than this = no data on screen
#define JD_STORE_STALE_SLOW_MS 12000  // coolant and DSG temperature: polled every 5 s

typedef struct {
    jd_value_t value;
    uint32_t   at;      // when it was updated
    bool       seen;
} jd_reading_t;

typedef struct {
    jd_reading_t r[JD_SIG_COUNT];
    uint32_t     updates;
    int8_t       gear_seen;   // last gear worked out from group 008 (-1 = none): a new gear needs two reads
} jd_store_t;

void jd_store_init(jd_store_t *s);
// Engine: 61 63 (group 099), 61 07 (007), 61 0B (011), 41 05 / 41 0C / 41 78.
// DSG: 61 13 (019), 61 08 (008), 61 02 (002).
// Returns how many signals it updated (0 = not a message we use).
int  jd_store_apply(jd_store_t *s, jd_module_t mod, const uint8_t *msg, size_t len, uint32_t now);
// The reading if it is fresh, else NULL.
const jd_reading_t *jd_store_get(const jd_store_t *s, jd_signal_t sig, uint32_t now);
