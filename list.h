#pragma once
#include <stdio.h>
#include <stdlib.h>

typedef struct list list_t;

list_t *NewList();

void DeleteList(list_t **l);

int AppendNode(list_t *l);

list_t *CreateBuffer(size_t sizeKiB);
