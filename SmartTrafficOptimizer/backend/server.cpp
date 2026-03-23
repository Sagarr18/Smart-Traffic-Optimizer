#include <iostream>
#include <string>
#include <sstream>
#include <algorithm>
#include <winsock2.h>
#include "graph.h"
#include "dijkstra.h"

#pragma comment(lib, "Ws2_32.lib")

std::string escapeJsonString(const std::string& input) {
    std::string output;
    for (char c : input) {
        if (c == '"') output += "\\\"";
        else if (c == '\\') output += "\\\\";
        else output += c;
    }
    return output;
}

std::string getParam(const std::string& query, const std::string& key) {
    size_t pos = query.find(key + "=");
    if (pos == std::string::npos) return "";
    pos += key.length() + 1;
    size_t end = query.find('&', pos);
    if (end == std::string::npos) end = query.length();
    
    std::string val = query.substr(pos, end - pos);
    
    // Basic url decoding
    std::string decoded;
    for (size_t i = 0; i < val.length(); i++) {
        if (val[i] == '%') {
            if (i + 2 < val.length()) {
                int c;
                sscanf(val.substr(i + 1, 2).c_str(), "%x", &c);
                decoded += static_cast<char>(c);
                i += 2;
            }
        } else if (val[i] == '+') {
            decoded += ' ';
        } else {
            decoded += val[i];
        }
    }
    return decoded;
}

void handleRequest(SOCKET clientSocket, const std::string& request, const Graph& g) {
    std::string method, path, httpVersion;
    std::istringstream iss(request);
    iss >> method >> path >> httpVersion;

    std::string responseBody;
    std::string status = "200 OK";

    if (method == "GET") {
        std::string route = path;
        std::string query = "";
        size_t qPos = path.find('?');
        if (qPos != std::string::npos) {
            route = path.substr(0, qPos);
            query = path.substr(qPos + 1);
        }

        if (route == "/route") {
            std::string source = getParam(query, "source");
            std::string dest = getParam(query, "dest");
            std::string trafficStr = getParam(query, "traffic");
            
            if (source.empty() || dest.empty()) {
                status = "400 Bad Request";
                responseBody = R"({"error": "Missing source or dest"})";
            } else if (source == dest) {
                status = "400 Bad Request";
                responseBody = R"({"error": "Source and destination cannot be the same"})";
            } else if (!g.hasCity(source) || !g.hasCity(dest)) {
                status = "404 Not Found";
                responseBody = R"({"error": "City not available in system"})";
            } else {
                int traffic = 0;
                if (!trafficStr.empty()) {
                    try { traffic = std::stoi(trafficStr); } catch (...) {}
                }
                
                int sourceId = g.getCityId(source);
                int destId = g.getCityId(dest);
                RouteResult result = Dijkstra::findShortestPath(g, sourceId, destId, traffic);
                
                if (result.cost == -1) {
                    status = "404 Not Found";
                    responseBody = R"({"error": "No route found"})";
                } else {
                    responseBody = "{\"path\": [";
                    for (size_t i = 0; i < result.path.size(); ++i) {
                        responseBody += "\"" + escapeJsonString(result.path[i]) + "\"";
                        if (i < result.path.size() - 1) responseBody += ", ";
                    }
                    responseBody += "], \"cost\": " + std::to_string(result.cost);
                    responseBody += ", \"reason\": \"" + escapeJsonString(result.reason) + "\"}";
                }
            }
        } else if (route == "/graph") {
            responseBody = "{\"cities\": [";
            int n = g.getNumNodes();
            for (int i = 0; i < n; ++i) {
                responseBody += "\"" + escapeJsonString(g.getCityName(i)) + "\"";
                if (i < n - 1) responseBody += ", ";
            }
            responseBody += "], \"edges\": [";
            bool first = true;
            for (int u = 0; u < n; ++u) {
                for (const auto& edge : g.getAdjList()[u]) {
                    if (u < edge.to) {
                        if (!first) responseBody += ", ";
                        responseBody += "{\"u\": \"" + escapeJsonString(g.getCityName(u)) + "\", ";
                        responseBody += "\"v\": \"" + escapeJsonString(g.getCityName(edge.to)) + "\", ";
                        responseBody += "\"weight\": " + std::to_string(edge.weight) + "}";
                        first = false;
                    }
                }
            }
            responseBody += "]}";
        } else {
            status = "404 Not Found";
            responseBody = R"({"error": "Not found"})";
        }
    }

    std::string response = "HTTP/1.1 " + status + "\r\n";
    response += "Access-Control-Allow-Origin: *\r\n";
    response += "Content-Type: application/json\r\n";
    response += "Content-Length: " + std::to_string(responseBody.length()) + "\r\n";
    response += "Connection: close\r\n\r\n";
    response += responseBody;

    send(clientSocket, response.c_str(), response.length(), 0);
    closesocket(clientSocket);
}

int main() {
    Graph g;
    g.addEdge("Mumbai", "Delhi", 1400); // Direct highway, 1 edge
    g.addEdge("Mumbai", "Surat", 500); 
    g.addEdge("Surat", "Delhi", 600);   // Backroad, 2 edges (1100 total)
    // Traffic = 0: M->S->D = 1100 (wins)
    // Traffic = 500: M->S->D = 1100 + 1000 = 2100. M->D = 1400 + 500 = 1900 (wins)
    g.addEdge("Delhi", "Jaipur", 300);
    g.addEdge("Mumbai", "Jaipur", 1200);
    g.addEdge("Mumbai", "Pune", 150);
    g.addEdge("Pune", "Bangalore", 850);
    g.addEdge("Bangalore", "Chennai", 350);
    g.addEdge("Mumbai", "Ahmedabad", 500);
    g.addEdge("Ahmedabad", "Jaipur", 650); 
    g.addEdge("Delhi", "Agra", 200);
    g.addEdge("Agra", "Lucknow", 350);
    g.addEdge("Lucknow", "Kolkata", 1000);
    g.addEdge("Delhi", "Kolkata", 1500);
    g.addEdge("Kolkata", "Chennai", 1650);
    g.addEdge("Bangalore", "Hyderabad", 550);
    g.addEdge("Hyderabad", "Kolkata", 1450);
    g.addEdge("Hyderabad", "Pune", 600);
    g.addEdge("Jaipur", "Agra", 240);

    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed." << std::endl;
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (serverSocket == INVALID_SOCKET) {
        std::cerr << "Socket creation failed." << std::endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(8080);

    if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        std::cerr << "Bind failed." << std::endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    if (listen(serverSocket, 10) == SOCKET_ERROR) {
        std::cerr << "Listen failed." << std::endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    std::cout << "Starting server on http://localhost:8080" << std::endl;

    while (true) {
        SOCKET clientSocket = accept(serverSocket, NULL, NULL);
        if (clientSocket == INVALID_SOCKET) continue;

        char buffer[4096] = {0};
        int bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
        if (bytesReceived > 0) {
            handleRequest(clientSocket, std::string(buffer), g);
        } else {
            closesocket(clientSocket);
        }
    }

    closesocket(serverSocket);
    WSACleanup();
    return 0;
}
