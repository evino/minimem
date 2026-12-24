#include "chase.h"

#include <stdlib.h>

// Choose a size relative to the CPU's caches: a buffer that fits in a given
// cache level measures that level, and a larger one spills into the next.
#define BUFFER_SIZE_KIB 12000

int main(void) {
	list_t *buffer = CreateBuffer(BUFFER_SIZE_KIB);
	if (buffer == NULL) {
		return EXIT_FAILURE;
	}

	int result = Chase(buffer);
	DeleteList(&buffer);

	return result == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
