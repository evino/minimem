#include "list.h"

// Node data structure
typedef struct node node_t;
struct node {
	node_t *next;
	char padding[56];
};


// List data structure
struct list {
	node_t *head;
	node_t *tail;
	// node_t *cursor;
	size_t nodes;
	size_t buffer_size_KiB;
};

// Node constructor
node_t *NewNode() {
	node_t *n = malloc(sizeof(node_t));
	n->next = NULL;

	return n;
}

// Node destructor
void DeleteNode(node_t **n) {
	if (*n != NULL) {
		*n = NULL;
		// **n = NULL;
	}

	free(*n);
	// free(**n);
}

// List Constructor
list_t *NewList() {
	list_t *l = malloc(sizeof(list_t));
	l->head = NULL;
	l->tail = NULL;
	l->nodes = 0;
	l->buffer_size_KiB=0;

	return l;
}

// Append Node
int AppendNode(list_t *l) {
	node_t *n = NewNode();
	// if list is initially empty
	if (l->head == NULL && l->nodes == 0) {
		l->head = n;
		l->tail = n;
		l->nodes += 1;
		return 0;
	}

	l->tail->next = n;
	l->tail = n;
	l->nodes += 1;

	return 0;
}

// Create buffer sized to what user defined
list_t *CreateBuffer(size_t sizeKiB) {
	size_t nodesNeeded = (sizeKiB / 64) * 1000;
	printf("nodes needed: %lu\n", nodesNeeded);
	list_t *buffer = NewList();

	buffer->head = malloc(nodesNeeded * sizeof(node_t));
	buffer->nodes = nodesNeeded;
//	for (size_t i = 0; i < nodesNeeded; i += 1) {
//		AppendNode(buffer);
//	}


	return buffer;
}


size_t* Shuffle(list_t *l) {
	srand(time(NULL));
	size_t *order = malloc(sizeof(size_t) * l->nodes);

	for (size_t i = 0; i < l->nodes; i++) {
		order[i] = i;
	}
	// Randomize order
	for (size_t i = l->nodes - 1; i > 0; i--) {
		size_t j = rand() % (i + 1);   // random position from 0
		size_t tmp = order[i];         // swap order[i] and order[j]
    		order[i] = order[j];
    		order[j] = tmp;
	}

	//for (size_t i = 0; i < l->nodes; i++) {
	//	printf("order[%lu]: %lu\n", i, order[i]);
	//}

	return order;
}

void Chase(list_t *l) {
	size_t *randomizedOrder = Shuffle(l);
	node_t *node_ptr = l->head;

	for (size_t i = 0; i < l->nodes; i++) {
        	node_t *from = l->head + randomizedOrder[i];
        	node_t *to   = l->head + randomizedOrder[(i + 1) % l->nodes];
        	from->next = to;
	}
	struct timespec t0, t1;
	clock_gettime(CLOCK_MONOTONIC, &t0);
	for (size_t i = 0; i < l->nodes; i += 1) {
		node_ptr = node_ptr->next;
		// printf("addr: %x\n", node_ptr);
	}
	clock_gettime(CLOCK_MONOTONIC, &t1);
	double ns = (t1.tv_sec - t0.tv_sec) * 1e9 + (t1.tv_nsec - t0.tv_nsec);
	printf("%.2f ns per hop (%p)\n", ns / l->nodes, (void *)node_ptr);

	return;
}

