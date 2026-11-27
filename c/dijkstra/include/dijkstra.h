#ifndef DIJKSTRA_H
#define DIJKSTRA_H

#include "graph.h"
#include "heap.h"

int dijkstra(const Graph *g, int src, double dist[], int parent[], int trace);
void printState(const Graph *g, int iter, int u, const double dist[],
                const int parent[], const MinHeap *h);
void printPaths(const Graph *g, int src, const double dist[],
                const int parent[]);

#endif
