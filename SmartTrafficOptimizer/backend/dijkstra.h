#pragma once
#include "graph.h"
#include <vector>
#include <string>

struct RouteResult {
    std::vector<std::string> path;
    int cost;
    std::string reason;
};

class Dijkstra {
public:
    static RouteResult findShortestPath(const Graph& graph, int sourceId, int destId, int traffic);
};
