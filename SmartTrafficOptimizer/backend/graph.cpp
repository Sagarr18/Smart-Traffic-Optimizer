#include "graph.h"

Graph::Graph() {}

void Graph::addCity(const std::string& city) {
    if (cityToId.find(city) == cityToId.end()) {
        int id = idToCity.size();
        cityToId[city] = id;
        idToCity.push_back(city);
        adjList.push_back(std::vector<Edge>());
    }
}

void Graph::addEdge(const std::string& u, const std::string& v, int weight) {
    if (!hasCity(u)) addCity(u);
    if (!hasCity(v)) addCity(v);

    int idU = cityToId[u];
    int idV = cityToId[v];

    adjList[idU].push_back({idV, weight});
    adjList[idV].push_back({idU, weight}); // Undirected roads
}

int Graph::getCityId(const std::string& city) const {
    auto it = cityToId.find(city);
    if (it != cityToId.end()) {
        return it->second;
    }
    return -1;
}

std::string Graph::getCityName(int id) const {
    if (id >= 0 && id < idToCity.size()) {
        return idToCity[id];
    }
    return "";
}

const std::vector<std::vector<Edge>>& Graph::getAdjList() const {
    return adjList;
}

int Graph::getNumNodes() const {
    return idToCity.size();
}

bool Graph::hasCity(const std::string& city) const {
    return cityToId.find(city) != cityToId.end();
}
