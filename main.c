#include "list.h"

int main(int argc, char **argv) {
	printf("Hello from main\n");

	size_t bufferSizeKiB = 1600000;
	list_t *buffer = CreateBuffer(bufferSizeKiB);

	size_t *ordering = Shuffle(buffer);

	return 0;
}

