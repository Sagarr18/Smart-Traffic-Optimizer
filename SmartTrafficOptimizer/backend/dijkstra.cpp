#include "dijkstra.h"
#include <queue>
#include <limits>
#include <algorithm>

RouteResult Dijkstra::findShortestPath(const Graph& graph, int sourceId, int destId, int traffic) {
    int n = graph.getNumNodes();
    std::vector<int> dist(n, std::numeric_limits<int>::max());
    std::vector<int> parent(n, -1);
    
    // priority queue stores pairs of (distance, node)
    std::priority_queue<std::pair<int, int>, std::vector<std::pair<int, int>>, std::greater<std::pair<int, int>>> pq;

    dist[sourceId] = 0;
    pq.push({0, sourceId});

    const auto& adjList = graph.getAdjList();

    while (!pq.empty()) {
        int u = pq.top().second;
        int d = pq.top().first;
        pq.pop();

        if (d > dist[u]) continue;
        
        if (u == destId) break;

        for (const auto& edge : adjList[u]) {
            int v = edge.to;
            // Add dynamic traffic weight to the road weight
            int weight = edge.weight + traffic;

            if (dist[u] + weight < dist[v]) {
                dist[v] = dist[u] + weight;
                parent[v] = u;
                pq.push({dist[v], v});
            }
        }
    }

    RouteResult result;
    if (dist[destId] == std::numeric_limits<int>::max()) {
        result.cost = -1;
        result.reason = "No path exists";
        return result;
    }

    // Reconstruct path
    int curr = destId;
    std::vector<std::string> reversePath;
    while (curr != -1) {
        reversePath.push_back(graph.getCityName(curr));
        curr = parent[curr];
    }

    std::reverse(reversePath.begin(), reversePath.end());
    result.path = reversePath;
    result.cost = dist[destId];
    
    if (traffic > 0) {
        result.reason = "Route changed dynamically based on real-time traffic.";
    } else {
        result.reason = "Optimal route found under normal conditions.";
    }

    return result;
}
