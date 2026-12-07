// Passive decoder for listen-only mode: rebuilds the engine's replies to another
// tester (VCDS / macvagdiag) from overheard frames. Never sends anything; never ACKs.
#pragma once
#include <stddef.h>
#include "jd/can_frame.h"
#include "jd/isotp.h"
#include "jd/store.h"

#define JD_SNIFF_OBD_RX_ID   0x7E8   // engine's OBD-II replies
#define JD_SNIFF_TP20_RX_ID  0x300   // engine -> tester TP 2.0 channel (as negotiated by VCDS)
#define JD_SNIFF_MAX_MSG     128

typedef struct {
    jd_isotp_rx_t obd;
    uint8_t  msg[JD_SNIFF_MAX_MSG];
    uint16_t len, expected;
    bool     active;
    uint8_t  last[8];
    uint8_t  last_len;
    uint32_t frames, messages;
    int16_t  setup_addr;   // TP 2.0 address the tester last asked for (-1 = none)
    jd_module_t module;    // whose channel the 300 replies belong to (ENGINE until a setup is seen)
} jd_sniff_t;

void jd_sniff_init(jd_sniff_t *s);
static inline jd_module_t jd_sniff_module(const jd_sniff_t *s) { return s->module; }
// Returns true when a whole engine reply is complete; *msg/*len point into s.
bool jd_sniff_feed(jd_sniff_t *s, const jd_frame_t *f, const uint8_t **msg, size_t *len);
