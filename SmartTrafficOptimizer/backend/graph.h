#pragma once
#include <string>
#include <vector>
#include <map>

struct Edge {
    int to;
    int weight;
};

class Graph {
private:
    std::map<std::string, int> cityToId;
    std::vector<std::string> idToCity;
    std::vector<std::vector<Edge>> adjList;

public:
    Graph();
    void addCity(const std::string& city);
    void addEdge(const std::string& u, const std::string& v, int weight);
    int getCityId(const std::string& city) const;
    std::string getCityName(int id) const;
    const std::vector<std::vector<Edge>>& getAdjList() const;
    int getNumNodes() const;
    bool hasCity(const std::string& city) const;
};
