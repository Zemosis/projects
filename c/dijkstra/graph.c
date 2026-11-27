#include "graph.h"
#include "util.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LINE_MAX_LEN 4096

// Prototype
static int cmpLong(const void *a, const void *b);
static void addEdge(EdgeList *el, long u, long v, double w);
static int readError(FILE *fp, EdgeList *el);

// Reads "u v w" lines into el. Blank lines and lines starting with '#' or
// '%' are skipped. Returns 0 on success, -1 on error.
int readEdgeList(const char *filename, EdgeList *el) {
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        perror(filename);
        return -1;
    }

    el->m = 0;
    el->cap = 1024;
    el->e = safeMalloc(el->cap * sizeof(Edge));

    char line[LINE_MAX_LEN];
    long lineNo = 0;
    int warnedNoWeight = 0;

    while (fgets(line, sizeof line, fp) != NULL) {
        char *p = line;
        char *end;
        lineNo++;

        while (isspace((unsigned char)*p)) {
            p++;
        }
        if (*p == '\0' || *p == '#' || *p == '%') {
            continue;
        }

        long u = strtol(p, &end, 10);
        int ok = end != p;
        p = end;
        long v = strtol(p, &end, 10);
        ok = ok && end != p;
        p = end;
        if (!ok) {
            fprintf(stderr, "error: %s:%ld: expected \"node node weight\"\n",
                    filename, lineNo);
            return readError(fp, el);
        }

        while (isspace((unsigned char)*p)) {
            p++;
        }

        // A missing weight is treated as 1 (unweighted edge lists)
        double w = 1.0;
        if (*p == '\0') {
            if (!warnedNoWeight) {
                fprintf(stderr,
                        "warning: %s:%ld has no weight, using 1 "
                        "(further warnings suppressed)\n",
                        filename, lineNo);
                warnedNoWeight = 1;
            }
        } else {
            w = strtod(p, &end);
            if (end == p) {
                fprintf(stderr,
                        "error: %s:%ld: expected \"node node weight\"\n",
                        filename, lineNo);
                return readError(fp, el);
            }
            // Dijkstra is only correct for non-negative weights
            if (isnan(w) || isinf(w) || w < 0) {
                fprintf(stderr,
                        "error: %s:%ld: weight must be a finite, non-negative "
                        "number\n",
                        filename, lineNo);
                return readError(fp, el);
            }
        }

        addEdge(el, u, v, w);
    }

    if (el->m == 0) {
        fprintf(stderr, "error: %s contains no edges\n", filename);
        return readError(fp, el);
    }
    fclose(fp);
    return 0;
}

// Builds the CSR adjacency list. Node labels are sorted and de-duplicated so
// node index i <-> label[i]. An undirected edge is stored in both directions
// (a self-loop only once). Overwrites el's u, v with node indices.
void buildGraph(EdgeList *el, int directed, Graph *g) {
    // Collect every label, sort, and remove duplicates
    long *all = safeMalloc(2 * el->m * sizeof(long));
    for (size_t i = 0; i < el->m; i++) {
        all[2 * i] = el->e[i].u;
        all[2 * i + 1] = el->e[i].v;
    }
    qsort(all, 2 * el->m, sizeof(long), cmpLong);

    int n = 0;
    for (size_t i = 0; i < 2 * el->m; i++) {
        if (i == 0 || all[i] != all[i - 1]) {
            all[n++] = all[i];
        }
    }

    g->n = n;
    g->m = el->m;
    g->directed = directed;
    g->label = safeMalloc((size_t)n * sizeof(long));
    memcpy(g->label, all, (size_t)n * sizeof(long));
    free(all);

    // Relabel edges and count each node's out-degree
    g->offset = safeCalloc((size_t)n + 1, sizeof(size_t));
    for (size_t i = 0; i < el->m; i++) {
        el->e[i].u = findNodeIndex(g, el->e[i].u);
        el->e[i].v = findNodeIndex(g, el->e[i].v);
        g->offset[el->e[i].u + 1]++;
        if (!directed && el->e[i].u != el->e[i].v) {
            g->offset[el->e[i].v + 1]++;
        }
    }

    // Prefix sums give the start of each node's neighbor block
    for (int k = 1; k <= n; k++) {
        g->offset[k] += g->offset[k - 1];
    }
    size_t total = g->offset[n];

    // Place every edge into its block
    g->adj = safeMalloc(total * sizeof(int));
    g->wt = safeMalloc(total * sizeof(double));
    size_t *fill = safeMalloc((size_t)n * sizeof(size_t));
    memcpy(fill, g->offset, (size_t)n * sizeof(size_t));

    for (size_t i = 0; i < el->m; i++) {
        int u = (int)el->e[i].u;
        int v = (int)el->e[i].v;
        double w = el->e[i].w;

        g->adj[fill[u]] = v;
        g->wt[fill[u]++] = w;
        if (!directed && u != v) {
            g->adj[fill[v]] = u;
            g->wt[fill[v]++] = w;
        }
    }
    free(fill);
}

// Binary search for a label, returns its node index or -1 if not found
int findNodeIndex(const Graph *g, long label) {
    int lo = 0;
    int hi = g->n - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        if (g->label[mid] == label) {
            return mid;
        }
        if (g->label[mid] < label) {
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
    }
    return -1;
}

void freeGraph(Graph *g) {
    free(g->label);
    free(g->offset);
    free(g->adj);
    free(g->wt);
}

// qsort comparator for longs
static int cmpLong(const void *a, const void *b) {
    long x = *(const long *)a;
    long y = *(const long *)b;
    return (x > y) - (x < y);
}

// Appends one edge, doubling the array when it is full
static void addEdge(EdgeList *el, long u, long v, double w) {
    if (el->m == el->cap) {
        el->cap *= 2;
        el->e = safeRealloc(el->e, el->cap * sizeof(Edge));
    }
    el->e[el->m].u = u;
    el->e[el->m].v = v;
    el->e[el->m].w = w;
    el->m++;
}

// Closes the file and frees the edges read so far, returns -1
static int readError(FILE *fp, EdgeList *el) {
    fclose(fp);
    free(el->e);
    el->e = NULL;
    return -1;
}
