#ifndef HEAP_H
#define HEAP_H

// Indexed binary min-heap. Keys live in dist[], and pos[] lets decrease-key
// find a node's slot in O(1).
typedef struct MinHeap {
        int *node; // node[k] = node stored in heap slot k
        int *pos;  // pos[v] = heap slot of v, -1 if v is not in the heap
        int size;
} MinHeap;

void heapInit(MinHeap *h, int capacity);
void heapFree(MinHeap *h);
int heapIsEmpty(const MinHeap *h);
int heapContains(const MinHeap *h, int v);
void heapInsert(MinHeap *h, int v, const double dist[]);
int heapExtractMin(MinHeap *h, const double dist[]);
void heapDecreaseKey(MinHeap *h, int v, const double dist[]);

#endif
