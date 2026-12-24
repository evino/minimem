#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

typedef struct list list_t;

list_t *NewList();

void DeleteList(list_t **l);

int AppendNode(list_t *l);

list_t *CreateBuffer(size_t sizeKiB);

// Returns array of shuffled ordering
size_t* Shuffle(list_t *l);

// Does chase alg thru list
void Chase(list_t *l);

