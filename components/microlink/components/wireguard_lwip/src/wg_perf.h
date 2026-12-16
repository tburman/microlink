/*
 * WireGuard data-path timing probes (measurement only).
 *
 * All slots are updated with esp_timer_get_time() (core-independent; the
 * data path runs on both the TCPIP task and the microlink tasks). The
 * WG_PERF_PROBES macro is a build flag; when it is undefined every macro
 * below compiles to nothing and wg_perf_add_* never runs.
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

enum {
	WG_PERF_UP_IP4_INPUT_AP = 0,
	WG_PERF_UP_ROUTE_HOOK,
	WG_PERF_UP_NAPT_FWD,
	WG_PERF_UP_TX_ALLOC_MEMSET,
	WG_PERF_UP_TX_LOCK_COPY,
	WG_PERF_UP_TX_ENCRYPT,
	WG_PERF_UP_TX_PEER_OUTPUT,
	WG_PERF_UP_TX_FREE,
	WG_PERF_WIFI_TX,
	WG_PERF_DN_IP4_INPUT_STA,
	WG_PERF_DN_NETIO,
	WG_PERF_DN_QUEUE_WAIT,
	WG_PERF_DN_ALLOC_TAKE,
	WG_PERF_DN_NETWORK_RX,
	WG_PERF_DN_ALLOC_MEMSET,
	WG_PERF_DN_DECRYPT,
	WG_PERF_DN_NETIF_INPUT,
	WG_PERF_DN_IP4_INPUT_WG,
	WG_PERF_PROBE_OVERHEAD,
	WG_PERF_SLOT_COUNT
};

typedef struct {
	const char *name;
	uint32_t count;
	uint32_t max_us;
	uint64_t us_total;
} wg_perf_slot_t;

void wg_perf_reset(void);
int wg_perf_read(wg_perf_slot_t *out, int max_slots);

#ifdef WG_PERF_PROBES
#include "esp_timer.h"
void wg_perf_add_us(int slot, int64_t t0);
void wg_perf_add_dur(int slot, uint64_t us);
#define WG_PERF_T0(var) int64_t var = esp_timer_get_time()
#define WG_PERF_ADD(slot, var) wg_perf_add_us((slot), (var))
#define WG_PERF_ADD_DUR(slot, dur) wg_perf_add_dur((slot), (dur))
#else
#define WG_PERF_T0(var) ((void)0)
#define WG_PERF_ADD(slot, var) ((void)0)
#define WG_PERF_ADD_DUR(slot, dur) ((void)0)
#endif
