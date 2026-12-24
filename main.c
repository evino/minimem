#include "chase.h"
#include "sweep.h"

#include <ctype.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// Buffer size for a single run without -b. Choose it relative to the CPU's caches: a
// buffer that fits in a given cache level measures that level, and a larger one
// spills into the next.
#define DEFAULT_BUFFER_SIZE_KIB 12000

// Prints the size in KiB, or in MiB once it reaches 1 MiB
static void PrintBufferSize(size_t sizeKiB) {
	if (sizeKiB < 1024) {
		printf("buffer size: %zu KiB\n", sizeKiB);
	} else {
		printf("buffer size: %.2f MiB\n", sizeKiB / 1024.0);
	}
}

// Measures one buffer size and prints the result
static int RunSingle(size_t sizeKiB) {
	list_t *buffer = CreateBuffer(sizeKiB);
	if (buffer == NULL) {
		return -1;
	}
	PrintBufferSize(sizeKiB);

	chase_result_t result;
	int status = Chase(buffer, &result);
	DeleteList(&buffer);
	if (status != 0) {
		return -1;
	}

	printf("min %.2f ns per hop, median %.2f ns per hop (%zu trials of %zu hops)\n",
	       result.minNs, result.medianNs, result.trials, result.hopsPerTrial);
	return 0;
}

// Parses a whole number of KiB. Returns 0 on success, or prints an error and
// returns -1.
static int ParseSizeKiB(const char *text, size_t *sizeKiB) {
	// strtoull accepts signs and leading spaces, so require a digit first
	char *end = NULL;
	errno = 0;
	unsigned long long value = isdigit((unsigned char)text[0]) ? strtoull(text, &end, 10) : 0;

	if (end == NULL || *end != '\0') {
		fprintf(stderr, "error: '%s' is not a whole number of KiB\n", text);
		return -1;
	}
	if (errno == ERANGE || value > SIZE_MAX) {
		fprintf(stderr, "error: buffer size '%s' is too large\n", text);
		return -1;
	}

	*sizeKiB = value;
	return 0;
}

static int Usage(const char *program) {
	fprintf(stderr,
	        "usage: %s [-b KiB]   measure one buffer size (default %d KiB)\n"
	        "       %s sweep      measure a range of sizes across the cache levels\n",
	        program, DEFAULT_BUFFER_SIZE_KIB, program);
	return EXIT_FAILURE;
}

int main(int argc, char **argv) {
	size_t sizeKiB = DEFAULT_BUFFER_SIZE_KIB;
	int sizeGiven = 0;

	int option;
	while ((option = getopt(argc, argv, "b:")) != -1) {
		if (option != 'b') {
			return Usage(argv[0]);
		}
		if (ParseSizeKiB(optarg, &sizeKiB) != 0) {
			return EXIT_FAILURE;
		}
		sizeGiven = 1;
	}

	int status;
	if (optind == argc) {
		status = RunSingle(sizeKiB);
	} else if (optind == argc - 1 && strcmp(argv[optind], "sweep") == 0 && !sizeGiven) {
		// The sweep picks its own sizes, so it can't be combined with -b
		status = Sweep();
	} else {
		return Usage(argv[0]);
	}

	return status == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
