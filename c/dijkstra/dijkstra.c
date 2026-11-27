#include "dijkstra.h"
#include "util.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TABLE_COLS 10 // nodes per row block in the trace tables

// Fills dist[] and parent[] (node indices, -1 = none) for every node.
// The heap only holds the frontier: nodes that have been reached but are not
// final yet. Returns the number of nodes settled (= reachable nodes).
int dijkstra(const Graph *g, int src, double dist[], int parent[], int trace) {
    char *done = safeCalloc((size_t)g->n, 1);

    for (int v = 0; v < g->n; v++) {
        dist[v] = INFINITY;
        parent[v] = -1;
    }
    dist[src] = 0.0;

    MinHeap h;
    heapInit(&h, g->n);
    heapInsert(&h, src, dist);
    if (trace) {
        printState(g, 0, -1, dist, parent, &h);
    }

    int iter = 0;
    while (!heapIsEmpty(&h)) {
        // Closest frontier node, its distance is now final
        int u = heapExtractMin(&h, dist);
        done[u] = 1;
        iter++;

        // Relax u's edges
        for (size_t k = g->offset[u]; k < g->offset[u + 1]; k++) {
            int v = g->adj[k];
            double newDist = dist[u] + g->wt[k];
            if (done[v] || newDist >= dist[v]) {
                continue;
            }
            dist[v] = newDist;
            parent[v] = u;
            if (heapContains(&h, v)) {
                heapDecreaseKey(&h, v, dist);
            } else {
                heapInsert(&h, v, dist);
            }
        }

        if (trace) {
            printState(g, iter, u, dist, parent, &h);
        }
    }

    heapFree(&h);
    free(done);
    return iter;
}

// Prints the distance array, parent array and min-heap (in array order) at the
// end of iteration iter. iter == 0 is the state right after initialization.
void printState(const Graph *g, int iter, int u, const double dist[],
                const int parent[], const MinHeap *h) {
    char buf[64];

    // Column width = longest label or distance string
    int width = 3;
    for (int v = 0; v < g->n; v++) {
        int len = snprintf(buf, sizeof buf, "%ld", g->label[v]);
        if (len > width) {
            width = len;
        }
        formatDist(dist[v], buf, sizeof buf);
        len = (int)strlen(buf);
        if (len > width) {
            width = len;
        }
    }

    if (iter == 0) {
        printf("\n=== Initialization ===\n");
    } else {
        formatDist(dist[u], buf, sizeof buf);
        printf(
            "\n=== Iteration %d: extract-min -> node %ld (distance %s) ===\n",
            iter, g->label[u], buf);
    }

    for (int start = 0; start < g->n; start += TABLE_COLS) {
        int stop = start + TABLE_COLS < g->n ? start + TABLE_COLS : g->n;

        printf("  node   |");
        for (int v = start; v < stop; v++) {
            printf(" %*ld", width, g->label[v]);
        }

        printf("\n  dist   |");
        for (int v = start; v < stop; v++) {
            formatDist(dist[v], buf, sizeof buf);
            printf(" %*s", width, buf);
        }

        printf("\n  parent |");
        for (int v = start; v < stop; v++) {
            if (parent[v] < 0) {
                printf(" %*s", width, "-");
            } else {
                printf(" %*ld", width, g->label[parent[v]]);
            }
        }
        printf("\n");
    }

    printf("  heap   | [");
    if (h->size == 0) {
        printf(" empty");
    }
    for (int k = 0; k < h->size; k++) {
        if (k > 0 && k % TABLE_COLS == 0) {
            printf("\n            ");
        }
        formatDist(dist[h->node[k]], buf, sizeof buf);
        printf(" %ld:%s", g->label[h->node[k]], buf);
    }
    printf(" ]   (node:distance, array order)\n");
}

// Prints every reachable node's shortest path from src, then the unreachable
// ones
void printPaths(const Graph *g, int src, const double dist[],
                const int parent[]) {
    int *path = safeMalloc((size_t)g->n * sizeof(int));
    int reachable = 0;
    int unreachable = 0;
    char buf[64];

    printf("\nShortest paths from node %ld:\n", g->label[src]);
    printf("  %-12s %-12s %s\n", "Destination", "Distance", "Path");

    for (int v = 0; v < g->n; v++) {
        if (isinf(dist[v])) {
            unreachable++;
            continue;
        }
        reachable++;

        // Walk back to the source (a loop, not recursion, so long paths
        // can't overflow the stack)
        int len = 0;
        for (int x = v; x != -1; x = parent[x]) {
            path[len++] = x;
        }

        // Print it forwards
        formatDist(dist[v], buf, sizeof buf);
        printf("  %-12ld %-12s ", g->label[v], buf);
        while (len > 0) {
            printf("%ld", g->label[path[--len]]);
            if (len > 0) {
                printf(" -> ");
            }
        }
        printf("\n");
    }

    printf("\n%d of %d nodes reachable from node %ld", reachable, g->n,
           g->label[src]);
    if (unreachable > 0 && unreachable <= 20) {
        printf("; unreachable:");
        for (int v = 0; v < g->n; v++) {
            if (isinf(dist[v])) {
                printf(" %ld", g->label[v]);
            }
        }
    } else if (unreachable > 0) {
        printf("; %d unreachable", unreachable);
    }
    printf("\n");
    free(path);
}
