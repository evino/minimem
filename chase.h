#pragma once

#include <stddef.h>

// A pool of cache-line-sized nodes used to measure memory latency by
// pointer chasing.
typedef struct list list_t;

typedef struct {
	double minNs;    // fastest trial, in ns per hop
	double medianNs; // typical trial, in ns per hop
	size_t trials;
	size_t hopsPerTrial;
} chase_result_t;

// Allocates a buffer of sizeKiB KiB. The nodes are not linked until Chase() is
// called. Prints an error and returns NULL if the size is zero or too large, or
// if allocation fails. Release with DeleteList().
list_t *CreateBuffer(size_t sizeKiB);

// Frees the list and its nodes, and sets the caller's pointer to NULL.
// Does nothing if the list is already NULL.
void DeleteList(list_t **l);

// Links the nodes into a random cycle, times several trials of following it, and
// stores the timings in result. Returns 0 on success, or prints an error and
// returns -1.
int Chase(list_t *l, chase_result_t *result);
