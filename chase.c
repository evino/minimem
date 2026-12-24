#include "chase.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

// Assumed cache line size. Each node fills one line, so every hop in the chase
// touches a different line.
#define CACHE_LINE_BYTES 64

// Number of timed trials. Odd, so the median is a single trial's result.
#define TRIALS 11

// Each trial makes at least this many hops, so timer overhead is negligible
// even for small buffers.
#define MIN_HOPS_PER_TRIAL 1000000

typedef struct node node_t;
struct node {
	node_t *next;
	char padding[CACHE_LINE_BYTES - sizeof(node_t *)];
};

// The nodes live in one contiguous array, so they can be indexed directly
// while being linked in any order.
struct list {
	node_t *nodes;
	size_t count;
};

// Prints the size in KiB, or in MiB once it reaches 1 MiB
static void PrintBufferSize(size_t sizeKiB, size_t count) {
	if (sizeKiB < 1024) {
		printf("buffer size: %zu KiB (%zu nodes)\n", sizeKiB, count);
	} else {
		printf("buffer size: %.2f MiB (%zu nodes)\n", sizeKiB / 1024.0, count);
	}
}

list_t *CreateBuffer(size_t sizeKiB) {
	if (sizeKiB == 0) {
		fprintf(stderr, "error: buffer size must be at least 1 KiB\n");
		return NULL;
	}

	// The first check keeps sizeKiB * 1024 from overflowing. The second is
	// needed because rand() can't produce indices above RAND_MAX, so a larger
	// list would not be fully shuffled.
	if (sizeKiB > SIZE_MAX / 1024 || sizeKiB * 1024 / sizeof(node_t) > RAND_MAX) {
		fprintf(stderr, "error: buffer size of %zu KiB is too large\n", sizeKiB);
		return NULL;
	}

	size_t count = sizeKiB * 1024 / sizeof(node_t);
	PrintBufferSize(sizeKiB, count);

	list_t *l = malloc(sizeof(*l));
	if (l == NULL) {
		perror("error: could not allocate list");
		return NULL;
	}

	// Align to the cache line so that no node straddles two lines
	l->nodes = aligned_alloc(CACHE_LINE_BYTES, count * sizeof(*l->nodes));
	if (l->nodes == NULL) {
		perror("error: could not allocate buffer");
		free(l);
		return NULL;
	}
	l->count = count;

	return l;
}

void DeleteList(list_t **l) {
	if (l == NULL || *l == NULL) {
		return;
	}

	free((*l)->nodes);
	free(*l);
	*l = NULL;
}

// Returns the indices 0..count-1 in random order, or NULL if allocation
// fails. The caller frees the array.
static size_t *ShuffledIndices(size_t count) {
	size_t *order = malloc(count * sizeof(*order));
	if (order == NULL) {
		perror("error: could not allocate shuffle order");
		return NULL;
	}

	for (size_t i = 0; i < count; i++) {
		order[i] = i;
	}

	// Fisher-Yates: swap each slot with a random slot at or below it
	srand(time(NULL));
	for (size_t i = count - 1; i > 0; i--) {
		size_t j = rand() % (i + 1);
		size_t tmp = order[i];
		order[i] = order[j];
		order[j] = tmp;
	}

	return order;
}

// Links every node into a single cycle in random order. The random order keeps
// the hardware prefetcher from guessing the next address, and the single cycle
// means count hops visit every node exactly once. Returns 0 on success, -1 on failure.
static int LinkRandomCycle(list_t *l) {
	size_t *order = ShuffledIndices(l->count);
	if (order == NULL) {
		return -1;
	}

	for (size_t i = 0; i < l->count; i++) {
		node_t *from = &l->nodes[order[i]];
		node_t *to = &l->nodes[order[(i + 1) % l->count]];
		from->next = to;
	}

	free(order);
	return 0;
}

static double ElapsedNs(struct timespec start, struct timespec end) {
	return (end.tv_sec - start.tv_sec) * 1e9 + (end.tv_nsec - start.tv_nsec);
}

// qsort comparator for ascending doubles
static int CompareDoubles(const void *a, const void *b) {
	double x = *(const double *)a;
	double y = *(const double *)b;
	return (x > y) - (x < y);
}

// Follows the chain for the given number of hops and returns the final node.
// Each load depends on the previous one, so the CPU can't overlap them and the
// loop time reflects memory latency.
static node_t *Follow(node_t *node, size_t hops) {
	for (size_t i = 0; i < hops; i++) {
		node = node->next;
	}

	return node;
}

int Chase(list_t *l) {
	if (l == NULL) {
		fprintf(stderr, "error: Chase called without a list\n");
		return -1;
	}

	if (LinkRandomCycle(l) != 0) {
		return -1;
	}

	// Use whole laps so every node is visited equally often
	size_t laps = (MIN_HOPS_PER_TRIAL + l->count - 1) / l->count;
	size_t hops = laps * l->count;
	double nsPerHop[TRIALS];

	// Untimed warm-up lap, so the first trial starts with the same cache state
	// as the rest
	node_t *node = Follow(l->nodes, l->count);

	for (size_t t = 0; t < TRIALS; t++) {
		struct timespec start, end;

		if (clock_gettime(CLOCK_MONOTONIC, &start) != 0) {
			perror("error: could not read clock");
			return -1;
		}
		node = Follow(node, hops);
		if (clock_gettime(CLOCK_MONOTONIC, &end) != 0) {
			perror("error: could not read clock");
			return -1;
		}

		nsPerHop[t] = ElapsedNs(start, end) / hops;
	}

	qsort(nsPerHop, TRIALS, sizeof(nsPerHop[0]), CompareDoubles);

	// The minimum is the run with the least interference, and the median is the
	// typical run. A large gap between them means the machine was noisy.
	// Printing the final pointer uses the result of the chase, which stops the
	// compiler from optimizing the loop away.
	printf("min %.2f ns per hop, median %.2f ns per hop (%d trials of %zu hops, %p)\n",
	       nsPerHop[0], nsPerHop[TRIALS / 2], TRIALS, hops, (void *)node);
	return 0;
}
