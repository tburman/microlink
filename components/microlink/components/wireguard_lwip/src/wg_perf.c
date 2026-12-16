/*
 * WireGuard data-path timing probes (measurement only).
 *
 * One fixed table of slots, each with total microseconds, count and max
 * microseconds. Updated with atomics because the upload path runs on the
 * TCPIP task and the download path on the microlink net_io and wg_mgr
 * tasks. Disabled at build time unless WG_PERF_PROBES is defined.
 */
#include "wg_perf.h"
#include <stddef.h>
#include <string.h>

static const char *const s_names[WG_PERF_SLOT_COUNT] = {
	"up_ip4_input_ap",
	"up_route_hook",
	"up_napt_fwd",
	"up_tx_alloc_memset",
	"up_tx_lock_copy",
	"up_tx_encrypt",
	"up_tx_peer_output",
	"up_tx_free",
	"wifi_tx",
	"dn_ip4_input_sta",
	"dn_netio",
	"dn_queue_wait",
	"dn_alloc_take",
	"dn_network_rx",
	"dn_alloc_memset",
	"dn_decrypt",
	"dn_netif_input",
	"dn_ip4_input_wg",
	"probe_overhead",
};

typedef struct {
	uint64_t us_total;
	uint32_t count;
	uint32_t max_us;
} wg_perf_entry_t;

static wg_perf_entry_t s_slots[WG_PERF_SLOT_COUNT];

void wg_perf_reset(void)
{
	for (int i = 0; i < WG_PERF_SLOT_COUNT; i++) {
		__atomic_store_n(&s_slots[i].us_total, 0, __ATOMIC_RELAXED);
		__atomic_store_n(&s_slots[i].count, 0, __ATOMIC_RELAXED);
		__atomic_store_n(&s_slots[i].max_us, 0, __ATOMIC_RELAXED);
	}
}

int wg_perf_read(wg_perf_slot_t *out, int max_slots)
{
	int n = max_slots < WG_PERF_SLOT_COUNT ? max_slots : WG_PERF_SLOT_COUNT;
	if (!out) return 0;
	for (int i = 0; i < n; i++) {
		out[i].name = s_names[i];
		out[i].us_total = __atomic_load_n(&s_slots[i].us_total, __ATOMIC_RELAXED);
		out[i].count = __atomic_load_n(&s_slots[i].count, __ATOMIC_RELAXED);
		out[i].max_us = __atomic_load_n(&s_slots[i].max_us, __ATOMIC_RELAXED);
	}
	return n;
}

#ifdef WG_PERF_PROBES
void wg_perf_add_dur(int slot, uint64_t us)
{
	if (slot < 0 || slot >= WG_PERF_SLOT_COUNT) return;
	__atomic_fetch_add(&s_slots[slot].us_total, us, __ATOMIC_RELAXED);
	__atomic_fetch_add(&s_slots[slot].count, 1, __ATOMIC_RELAXED);
	uint32_t us32 = us > UINT32_MAX ? UINT32_MAX : (uint32_t)us;
	uint32_t old = __atomic_load_n(&s_slots[slot].max_us, __ATOMIC_RELAXED);
	while (us32 > old &&
	       !__atomic_compare_exchange_n(&s_slots[slot].max_us, &old, us32,
	                                    true, __ATOMIC_RELAXED, __ATOMIC_RELAXED)) {
	}
}

void wg_perf_add_us(int slot, int64_t t0)
{
	int64_t dt = esp_timer_get_time() - t0;
	if (dt < 0) dt = 0;
	wg_perf_add_dur(slot, (uint64_t)dt);
}
#endif
