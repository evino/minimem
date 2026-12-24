#include "list.h"

int main(int argc, char **argv) {
	printf("Hello from main\n");

	size_t bufferSizeKiB = 12000;
	list_t *buffer = CreateBuffer(bufferSizeKiB);
	Chase(buffer);

	return 0;
}

