#include "chase.h"
#include "sweep.h"

#include <ctype.h>
#include <errno.h>
#include <getopt.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

static void PrintHelp(const char *program) {
	printf("Measures memory latency by following a random chain of pointers.\n"
	       "\n"
	       "usage:\n"
	       "  %s [-b KiB]   measure one buffer size\n"
	       "  %s sweep      measure a range of sizes, from L1d to DRAM\n"
	       "\n"
	       "options:\n"
	       "  -b KiB       buffer size as a whole number of KiB (default %d)\n"
	       "  -h, --help   show this help\n"
	       "\n"
	       "For steadier results, pin the program to one core:\n"
	       "  `taskset -c 2 %s sweep`\n"
	       "OR `numactl --physcpubind=1 --membind=0 %s sweep`\n",

	       program, program, DEFAULT_BUFFER_SIZE_KIB, program, program);
}

// Reports incorrect arguments and returns the exit status to use
static int UsageError(const char *program) {
	fprintf(stderr, "usage: %s [-b KiB] | sweep\nTry '%s --help' for more information.\n",
	        program, program);
	return EXIT_FAILURE;
}

int main(int argc, char **argv) {
	size_t sizeKiB = DEFAULT_BUFFER_SIZE_KIB;
	int sizeGiven = 0;

	static const struct option longOptions[] = {
		{"help", no_argument, NULL, 'h'},
		{NULL, 0, NULL, 0},
	};

	int option;
	while ((option = getopt_long(argc, argv, "b:h", longOptions, NULL)) != -1) {
		switch (option) {
		case 'b':
			if (ParseSizeKiB(optarg, &sizeKiB) != 0) {
				return EXIT_FAILURE;
			}
			sizeGiven = 1;
			break;
		case 'h':
			PrintHelp(argv[0]);
			return EXIT_SUCCESS;
		default:
			return UsageError(argv[0]);
		}
	}

	int status;
	if (optind == argc) {
		status = RunSingle(sizeKiB);
	} else if (optind == argc - 1 && strcmp(argv[optind], "sweep") == 0 && !sizeGiven) {
		// The sweep picks its own sizes, so it can't be combined with -b
		status = Sweep();
	} else {
		return UsageError(argv[0]);
	}

	return status == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
