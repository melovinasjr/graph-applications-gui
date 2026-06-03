/*
 * GraphEngine.c
 * Lab 11 - Graph Applications
 * C module for graph operations: graph generation, MST, shortest path,
 * articulation points, and independent verification.
 *
 * Compile on Windows:
 *     gcc GraphEngine.c -o GraphEngine.exe
 * Compile on Linux/macOS:
 *     gcc GraphEngine.c -o GraphEngine
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <time.h>

#define MAXV 200
#define MAXE 20000
#define INF 1000000000

typedef struct {
    int u, v, w;
} Edge;

typedef struct {
    int V;
    int E;
    Edge edges[MAXE];
} Graph;

typedef struct {
    int parent[MAXV];
    int rank[MAXV];
} DSU;

void usage(void) {
    printf("GraphEngine commands:\n");
    printf("  generate <vertices> <edges> [seed]\n");
    printf("  mst <graph_file>\n");
    printf("  shortest <graph_file> <source> <target>\n");
    printf("  articulation <graph_file>\n");
    printf("  verify <graph_file> <source> <target>\n");
}

int edge_exists(const Graph *g, int u, int v) {
    for (int i = 0; i < g->E; i++) {
        if ((g->edges[i].u == u && g->edges[i].v == v) ||
            (g->edges[i].u == v && g->edges[i].v == u)) return 1;
    }
    return 0;
}

int add_edge(Graph *g, int u, int v, int w) {
    if (u == v || u < 0 || v < 0 || u >= g->V || v >= g->V) return 0;
    if (g->E >= MAXE || edge_exists(g, u, v)) return 0;
    g->edges[g->E].u = u;
    g->edges[g->E].v = v;
    g->edges[g->E].w = w;
    g->E++;
    return 1;
}

void print_graph(const Graph *g) {
    printf("GRAPH %d %d\n", g->V, g->E);
    for (int i = 0; i < g->E; i++) {
        printf("EDGE %d %d %d\n", g->edges[i].u, g->edges[i].v, g->edges[i].w);
    }
}

int read_graph(const char *filename, Graph *g) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        fprintf(stderr, "ERROR cannot open graph file: %s\n", filename);
        return 0;
    }

    if (fscanf(fp, "%d %d", &g->V, &g->E) != 2) {
        fprintf(stderr, "ERROR invalid graph header. Expected: V E\n");
        fclose(fp);
        return 0;
    }
    if (g->V <= 0 || g->V > MAXV || g->E < 0 || g->E > MAXE) {
        fprintf(stderr, "ERROR graph size out of range.\n");
        fclose(fp);
        return 0;
    }
    for (int i = 0; i < g->E; i++) {
        if (fscanf(fp, "%d %d %d", &g->edges[i].u, &g->edges[i].v, &g->edges[i].w) != 3) {
            fprintf(stderr, "ERROR invalid edge line at edge %d.\n", i);
            fclose(fp);
            return 0;
        }
        if (g->edges[i].u < 0 || g->edges[i].v < 0 ||
            g->edges[i].u >= g->V || g->edges[i].v >= g->V ||
            g->edges[i].u == g->edges[i].v ||
            g->edges[i].w < 1 || g->edges[i].w > 99) {
            fprintf(stderr, "ERROR invalid edge value at edge %d.\n", i);
            fclose(fp);
            return 0;
        }
    }
    fclose(fp);
    return 1;
}

void dsu_init(DSU *d, int n) {
    for (int i = 0; i < n; i++) {
        d->parent[i] = i;
        d->rank[i] = 0;
    }
}

int dsu_find(DSU *d, int x) {
    if (d->parent[x] != x) d->parent[x] = dsu_find(d, d->parent[x]);
    return d->parent[x];
}

int dsu_union(DSU *d, int a, int b) {
    int ra = dsu_find(d, a);
    int rb = dsu_find(d, b);
    if (ra == rb) return 0;
    if (d->rank[ra] < d->rank[rb]) d->parent[ra] = rb;
    else if (d->rank[ra] > d->rank[rb]) d->parent[rb] = ra;
    else { d->parent[rb] = ra; d->rank[ra]++; }
    return 1;
}

int edge_cmp(const void *a, const void *b) {
    const Edge *ea = (const Edge *)a;
    const Edge *eb = (const Edge *)b;
    return ea->w - eb->w;
}

int kruskal_mst(const Graph *g, Edge mst[], int *mst_count) {
    Edge sorted[MAXE];
    for (int i = 0; i < g->E; i++) sorted[i] = g->edges[i];
    qsort(sorted, g->E, sizeof(Edge), edge_cmp);

    DSU d;
    dsu_init(&d, g->V);
    int total = 0;
    *mst_count = 0;
    for (int i = 0; i < g->E && *mst_count < g->V - 1; i++) {
        if (dsu_union(&d, sorted[i].u, sorted[i].v)) {
            mst[*mst_count] = sorted[i];
            total += sorted[i].w;
            (*mst_count)++;
        }
    }
    if (*mst_count != g->V - 1) return -1;
    return total;
}

int prim_mst_total(const Graph *g) {
    int selected[MAXV] = {0};
    int min_cost[MAXV];
    for (int i = 0; i < g->V; i++) min_cost[i] = INF;
    min_cost[0] = 0;
    int total = 0;

    for (int count = 0; count < g->V; count++) {
        int u = -1;
        for (int v = 0; v < g->V; v++) {
            if (!selected[v] && (u == -1 || min_cost[v] < min_cost[u])) u = v;
        }
        if (u == -1 || min_cost[u] == INF) return -1;
        selected[u] = 1;
        total += min_cost[u];
        for (int i = 0; i < g->E; i++) {
            int a = g->edges[i].u, b = g->edges[i].v, w = g->edges[i].w;
            int to = -1;
            if (a == u) to = b;
            else if (b == u) to = a;
            if (to != -1 && !selected[to] && w < min_cost[to]) min_cost[to] = w;
        }
    }
    return total;
}

void generate_graph(int V, int E, unsigned int seed) {
    int max_possible = V * (V - 1) / 2;
    if (V <= 0 || V > MAXV || E < V - 1 || E > max_possible) {
        fprintf(stderr, "ERROR vertices must be 1..%d and edges must be between V-1 and V(V-1)/2.\n", MAXV);
        return;
    }
    srand(seed);
    Graph g;
    g.V = V;
    g.E = 0;

    // First create a random spanning tree so the graph is connected.
    for (int v = 1; v < V; v++) {
        int u = rand() % v;
        int w = (rand() % 99) + 1;
        add_edge(&g, u, v, w);
    }

    // Add the remaining edges without duplicates.
    while (g.E < E) {
        int u = rand() % V;
        int v = rand() % V;
        int w = (rand() % 99) + 1;
        add_edge(&g, u, v, w);
    }
    print_graph(&g);
}

int build_matrix(const Graph *g, int mat[MAXV][MAXV]) {
    for (int i = 0; i < g->V; i++) {
        for (int j = 0; j < g->V; j++) mat[i][j] = INF;
        mat[i][i] = 0;
    }
    for (int i = 0; i < g->E; i++) {
        int u = g->edges[i].u, v = g->edges[i].v, w = g->edges[i].w;
        if (w < mat[u][v]) {
            mat[u][v] = w;
            mat[v][u] = w;
        }
    }
    return 1;
}

int dijkstra(const Graph *g, int src, int dst, int dist[], int prev[]) {
    int mat[MAXV][MAXV];
    int used[MAXV] = {0};
    build_matrix(g, mat);

    for (int i = 0; i < g->V; i++) {
        dist[i] = INF;
        prev[i] = -1;
    }
    dist[src] = 0;

    for (int count = 0; count < g->V; count++) {
        int u = -1;
        for (int i = 0; i < g->V; i++) {
            if (!used[i] && (u == -1 || dist[i] < dist[u])) u = i;
        }
        if (u == -1 || dist[u] == INF) break;
        used[u] = 1;
        for (int v = 0; v < g->V; v++) {
            if (!used[v] && mat[u][v] != INF && dist[u] + mat[u][v] < dist[v]) {
                dist[v] = dist[u] + mat[u][v];
                prev[v] = u;
            }
        }
    }
    return dist[dst];
}

int bellman_ford(const Graph *g, int src, int dst) {
    int dist[MAXV];
    for (int i = 0; i < g->V; i++) dist[i] = INF;
    dist[src] = 0;
    for (int pass = 0; pass < g->V - 1; pass++) {
        for (int i = 0; i < g->E; i++) {
            int u = g->edges[i].u, v = g->edges[i].v, w = g->edges[i].w;
            if (dist[u] != INF && dist[u] + w < dist[v]) dist[v] = dist[u] + w;
            if (dist[v] != INF && dist[v] + w < dist[u]) dist[u] = dist[v] + w;
        }
    }
    return dist[dst];
}

int edge_weight(const Graph *g, int u, int v) {
    int best = INF;
    for (int i = 0; i < g->E; i++) {
        if ((g->edges[i].u == u && g->edges[i].v == v) ||
            (g->edges[i].u == v && g->edges[i].v == u)) {
            if (g->edges[i].w < best) best = g->edges[i].w;
        }
    }
    return best;
}

void print_shortest(const Graph *g, int src, int dst) {
    if (src < 0 || dst < 0 || src >= g->V || dst >= g->V) {
        printf("ERROR invalid source or target vertex\n");
        return;
    }
    int dist[MAXV], prev[MAXV], path[MAXV], len = 0;
    int result = dijkstra(g, src, dst, dist, prev);
    if (result >= INF) {
        printf("SHORTEST_DISTANCE INF\n");
        printf("SHORTEST_PATH none\n");
        return;
    }
    for (int at = dst; at != -1; at = prev[at]) path[len++] = at;
    printf("SHORTEST_DISTANCE %d\n", result);
    printf("SHORTEST_PATH");
    for (int i = len - 1; i >= 0; i--) printf(" %d", path[i]);
    printf("\n");
    for (int i = len - 1; i > 0; i--) {
        int u = path[i], v = path[i - 1];
        printf("PATH_EDGE %d %d %d\n", u, v, edge_weight(g, u, v));
    }
}

void articulation_dfs(const Graph *g, int u, int parent, int visited[], int disc[], int low[], int ap[], int *time_counter) {
    visited[u] = 1;
    disc[u] = low[u] = ++(*time_counter);
    int children = 0;

    for (int i = 0; i < g->E; i++) {
        int v = -1;
        if (g->edges[i].u == u) v = g->edges[i].v;
        else if (g->edges[i].v == u) v = g->edges[i].u;
        if (v == -1) continue;

        if (!visited[v]) {
            children++;
            articulation_dfs(g, v, u, visited, disc, low, ap, time_counter);
            if (low[v] < low[u]) low[u] = low[v];
            if (parent == -1 && children > 1) ap[u] = 1;
            if (parent != -1 && low[v] >= disc[u]) ap[u] = 1;
        } else if (v != parent) {
            if (disc[v] < low[u]) low[u] = disc[v];
        }
    }
}

void find_articulation(const Graph *g, int ap[]) {
    int visited[MAXV] = {0};
    int disc[MAXV] = {0};
    int low[MAXV] = {0};
    int time_counter = 0;
    for (int i = 0; i < g->V; i++) ap[i] = 0;
    for (int i = 0; i < g->V; i++) {
        if (!visited[i]) articulation_dfs(g, i, -1, visited, disc, low, ap, &time_counter);
    }
}

void print_articulation(const Graph *g) {
    int ap[MAXV];
    find_articulation(g, ap);
    int count = 0;
    printf("ARTICULATION_POINTS");
    for (int i = 0; i < g->V; i++) {
        if (ap[i]) { printf(" %d", i); count++; }
    }
    if (count == 0) printf(" none");
    printf("\n");
    if (count == 0) printf("BICONNECTED_GRAPH true\n");
    else printf("BICONNECTED_GRAPH false\n");
}

void dfs_ignore_vertex(const Graph *g, int start, int removed, int visited[]) {
    visited[start] = 1;
    for (int i = 0; i < g->E; i++) {
        int v = -1;
        if (g->edges[i].u == start) v = g->edges[i].v;
        else if (g->edges[i].v == start) v = g->edges[i].u;
        if (v != -1 && v != removed && !visited[v]) dfs_ignore_vertex(g, v, removed, visited);
    }
}

void brute_articulation(const Graph *g, int ap[]) {
    for (int removed = 0; removed < g->V; removed++) {
        int visited[MAXV] = {0};
        int start = -1;
        ap[removed] = 0;
        for (int i = 0; i < g->V; i++) {
            if (i != removed) { start = i; break; }
        }
        if (start == -1) continue;
        dfs_ignore_vertex(g, start, removed, visited);
        for (int i = 0; i < g->V; i++) {
            if (i != removed && !visited[i]) { ap[removed] = 1; break; }
        }
    }
}

void verify_graph(const Graph *g, int src, int dst) {
    Edge mst[MAXV];
    int mst_count = 0;
    int kruskal_total = kruskal_mst(g, mst, &mst_count);
    int prim_total = prim_mst_total(g);
    int mst_ok = (kruskal_total == prim_total && kruskal_total != -1 && mst_count == g->V - 1);

    int dist[MAXV], prev[MAXV];
    int dijkstra_total = dijkstra(g, src, dst, dist, prev);
    int bellman_total = bellman_ford(g, src, dst);
    int shortest_ok = (dijkstra_total == bellman_total);

    int tarjan_ap[MAXV], brute_ap[MAXV];
    find_articulation(g, tarjan_ap);
    brute_articulation(g, brute_ap);
    int art_ok = 1;
    for (int i = 0; i < g->V; i++) {
        if (tarjan_ap[i] != brute_ap[i]) { art_ok = 0; break; }
    }

    printf("VERIFY_MST %s Kruskal=%d Prim=%d Edges=%d\n", mst_ok ? "PASS" : "FAIL", kruskal_total, prim_total, mst_count);
    printf("VERIFY_SHORTEST %s Dijkstra=%d BellmanFord=%d Source=%d Target=%d\n", shortest_ok ? "PASS" : "FAIL", dijkstra_total, bellman_total, src, dst);
    printf("VERIFY_ARTICULATION %s TarjanVsBruteForce\n", art_ok ? "PASS" : "FAIL");
    printf("OVERALL %s\n", (mst_ok && shortest_ok && art_ok) ? "PASS" : "FAIL");
}

int main(int argc, char *argv[]) {
    if (argc < 2) { usage(); return 1; }

    if (strcmp(argv[1], "generate") == 0) {
        if (argc < 4) { usage(); return 1; }
        int V = atoi(argv[2]);
        int E = atoi(argv[3]);
        unsigned int seed = (argc >= 5) ? (unsigned int)atoi(argv[4]) : (unsigned int)time(NULL);
        generate_graph(V, E, seed);
        return 0;
    }

    Graph g;
    if (argc < 3 || !read_graph(argv[2], &g)) return 1;

    if (strcmp(argv[1], "mst") == 0) {
        Edge mst[MAXV];
        int count = 0;
        int total = kruskal_mst(&g, mst, &count);
        if (total == -1) {
            printf("MST_ERROR disconnected_graph\n");
            return 0;
        }
        printf("MST_TOTAL %d\n", total);
        for (int i = 0; i < count; i++) printf("MST_EDGE %d %d %d\n", mst[i].u, mst[i].v, mst[i].w);
    } else if (strcmp(argv[1], "shortest") == 0) {
        if (argc < 5) { usage(); return 1; }
        print_shortest(&g, atoi(argv[3]), atoi(argv[4]));
    } else if (strcmp(argv[1], "articulation") == 0) {
        print_articulation(&g);
    } else if (strcmp(argv[1], "verify") == 0) {
        if (argc < 5) { usage(); return 1; }
        verify_graph(&g, atoi(argv[3]), atoi(argv[4]));
    } else {
        usage();
        return 1;
    }
    return 0;
}
