#include "sweep.h"

#include "chase.h"

#include <limits.h>
#include <stdio.h>
#include <unistd.h>

// Smallest buffer in the sweep
#define SWEEP_START_KIB 4

// The sweep stops at this multiple of the last cache level, so that the final
// sizes are served mostly by DRAM
#define DRAM_MULTIPLE 8

// Sizes double each step, so one row per bit of size_t is always enough
#define MAX_ROWS (sizeof(size_t) * CHAR_BIT)

// Length of the longest bar in the chart, in characters
#define CHART_WIDTH 50

// Cache sizes in KiB, or 0 for a level that is missing or not reported
typedef struct {
	size_t l1d;
	size_t l2;
	size_t l3;
} cache_sizes_t;

// One measured buffer size
typedef struct {
	size_t sizeKiB;
	const char *level;
	double medianNs;
} sweep_row_t;

// Looks up one cache size. The _SC_LEVEL* names are a glibc extension.
static size_t CacheSizeKiB(int name) {
	long bytes = sysconf(name);
	return bytes > 0 ? (size_t)bytes / 1024 : 0;
}

// Names the smallest level that the whole buffer fits in
static const char *LevelName(const cache_sizes_t *caches, size_t sizeKiB) {
	if (sizeKiB <= caches->l1d) {
		return "L1d";
	}
	if (sizeKiB <= caches->l2) {
		return "L2";
	}
	if (sizeKiB <= caches->l3) {
		return "L3";
	}
	return "DRAM";
}

// Measures one buffer size, prints its table row, and stores it in row
static int SweepOne(const cache_sizes_t *caches, size_t sizeKiB, sweep_row_t *row) {
	list_t *buffer = CreateBuffer(sizeKiB);
	if (buffer == NULL) {
		return -1;
	}

	chase_result_t result;
	int status = Chase(buffer, &result);
	DeleteList(&buffer);
	if (status != 0) {
		return -1;
	}

	row->sizeKiB = sizeKiB;
	row->level = LevelName(caches, sizeKiB);
	row->medianNs = result.medianNs;

	printf("%10zu  %-5s  %8.2f  %8.2f\n", sizeKiB, row->level, result.minNs, result.medianNs);
	return 0;
}

// Draws the medians as horizontal bars on a linear scale from zero
static void PrintChart(const sweep_row_t *rows, size_t count) {
	double maxNs = 0;
	for (size_t i = 0; i < count; i++) {
		if (rows[i].medianNs > maxNs) {
			maxNs = rows[i].medianNs;
		}
	}
	if (maxNs <= 0) {
		return;
	}

	printf("\nmedian ns per hop\n");
	for (size_t i = 0; i < count; i++) {
		// Round to the nearest character, but always show at least one
		int length = (int)(rows[i].medianNs / maxNs * CHART_WIDTH + 0.5);
		if (length < 1) {
			length = 1;
		}

		printf("%10zu  %-5s  ", rows[i].sizeKiB, rows[i].level);
		for (int c = 0; c < length; c++) {
			putchar('#');
		}
		printf(" %.2f\n", rows[i].medianNs);
	}
}

int Sweep(void) {
	cache_sizes_t caches = {
		.l1d = CacheSizeKiB(_SC_LEVEL1_DCACHE_SIZE),
		.l2 = CacheSizeKiB(_SC_LEVEL2_CACHE_SIZE),
		.l3 = CacheSizeKiB(_SC_LEVEL3_CACHE_SIZE),
	};

	// Not every CPU has an L3
	size_t lastLevel = caches.l3 > 0 ? caches.l3 : caches.l2;
	if (caches.l1d == 0 || lastLevel == 0) {
		fprintf(stderr, "error: could not detect the cache sizes\n");
		return -1;
	}

	printf("caches: L1d %zu KiB, L2 %zu KiB, L3 %zu KiB\n\n", caches.l1d, caches.l2, caches.l3);
	printf("%10s  %-5s  %8s  %8s\n", "size (KiB)", "level", "min ns", "median");

	sweep_row_t rows[MAX_ROWS];
	size_t count = 0;
	for (size_t size = SWEEP_START_KIB; size <= lastLevel * DRAM_MULTIPLE; size *= 2) {
		if (SweepOne(&caches, size, &rows[count]) != 0) {
			return -1;
		}
		count++;
	}

	PrintChart(rows, count);

	return 0;
}
