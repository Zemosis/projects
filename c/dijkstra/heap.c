#include "heap.h"
#include "util.h"
#include <stdlib.h>

// Prototype
static int heapLess(int a, int b, const double dist[]);
static void heapSwap(MinHeap *h, int i, int j);
static void siftUp(MinHeap *h, int k, const double dist[]);
static void siftDown(MinHeap *h, int k, const double dist[]);

void heapInit(MinHeap *h, int capacity) {
    h->node = safeMalloc((size_t)capacity * sizeof(int));
    h->pos = safeMalloc((size_t)capacity * sizeof(int));
    for (int v = 0; v < capacity; v++) {
        h->pos[v] = -1;
    }
    h->size = 0;
}

void heapFree(MinHeap *h) {
    free(h->node);
    free(h->pos);
}

int heapIsEmpty(const MinHeap *h) { return h->size == 0; }

int heapContains(const MinHeap *h, int v) { return h->pos[v] != -1; }

void heapInsert(MinHeap *h, int v, const double dist[]) {
    h->node[h->size] = v;
    h->pos[v] = h->size;
    h->size++;
    siftUp(h, h->size - 1, dist);
}

// Removes and returns the node with the smallest distance
int heapExtractMin(MinHeap *h, const double dist[]) {
    int min = h->node[0];
    h->size--;
    if (h->size > 0) {
        h->node[0] = h->node[h->size];
        h->pos[h->node[0]] = 0;
        siftDown(h, 0, dist);
    }
    h->pos[min] = -1;
    return min;
}

// Call after dist[v] has been lowered
void heapDecreaseKey(MinHeap *h, int v, const double dist[]) {
    siftUp(h, h->pos[v], dist);
}

// Is a before b? Ties go to the smaller node id so the output is deterministic
static int heapLess(int a, int b, const double dist[]) {
    return dist[a] < dist[b] || (dist[a] == dist[b] && a < b);
}

// Swaps two heap slots and keeps pos[] in sync
static void heapSwap(MinHeap *h, int i, int j) {
    int temp = h->node[i];
    h->node[i] = h->node[j];
    h->node[j] = temp;
    h->pos[h->node[i]] = i;
    h->pos[h->node[j]] = j;
}

static void siftUp(MinHeap *h, int k, const double dist[]) {
    while (k > 0) {
        int parent = (k - 1) / 2;
        if (!heapLess(h->node[k], h->node[parent], dist)) {
            break;
        }
        heapSwap(h, k, parent);
        k = parent;
    }
}

static void siftDown(MinHeap *h, int k, const double dist[]) {
    while (1) {
        int left = 2 * k + 1;
        int right = left + 1;
        int smallest = k;

        if (left < h->size &&
            heapLess(h->node[left], h->node[smallest], dist)) {
            smallest = left;
        }
        if (right < h->size &&
            heapLess(h->node[right], h->node[smallest], dist)) {
            smallest = right;
        }
        if (smallest == k) {
            break;
        }
        heapSwap(h, k, smallest);
        k = smallest;
    }
}
