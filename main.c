#include "list.h"

int main(int argc, char **argv) {
	printf("Hello from main\n");

	size_t bufferSizeKiB = 16000;
	list_t *buffer = CreateBuffer(bufferSizeKiB);

	return 0;
}

