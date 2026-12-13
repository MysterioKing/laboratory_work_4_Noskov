#include "Network.h"

#include <algorithm>
#include <functional>
#include <limits>
#include <queue>

bool GasNetwork::connect(int pipeId, int inputStationId,
                         int outputStationId) {
    if (pipeId <= 0 || inputStationId <= 0 || outputStationId <= 0 ||
        inputStationId == outputStationId || isPipeUsed(pipeId)) {
        return false;
    }

    connections[nextConnectionId][inputStationId][pipeId] = outputStationId;
    nextConnectionId++;
    return true;
}

bool GasNetwork::disconnect(int connectionId) {
    return connections.erase(connectionId) > 0;
}

bool GasNetwork::isPipeUsed(int pipeId) const {
    for (const auto& connection : connections)
        for (const auto& input : connection.second)
            if (input.second.find(pipeId) != input.second.end()) return true;
    return false;
}

bool GasNetwork::isStationUsed(int stationId) const {
    for (const auto& connection : connections)
        for (const auto& input : connection.second)
            for (const auto& pipe : input.second)
                if (input.first == stationId || pipe.second == stationId)
                    return true;
    return false;
}

const std::unordered_map<int,
    std::unordered_map<int, std::unordered_map<int, int>>>&
GasNetwork::getConnections() const {
    return connections;
}

void GasNetwork::print(
    const std::unordered_map<int, Pipe>& pipes,
    const std::unordered_map<int, CompressorStation>& stations) const {
    if (connections.empty()) {
        std::cout << "The network has no connections.\n";
        return;
    }

    std::cout << "\nGas transportation network:\n";
    for (const auto& connection : connections)
        for (const auto& inputItem : connection.second)
            for (const auto& pipeItem : inputItem.second) {
                const Pipe& pipe = pipes.at(pipeItem.first);
                const CompressorStation& input = stations.at(inputItem.first);
                const CompressorStation& output = stations.at(pipeItem.second);

                std::cout << "Connection " << connection.first << ": station "
                          << input.getId() << " (" << input.getName()
                          << ") -- pipe " << pipe.getId()
                          << ", diameter " << pipe.getDiameter()
                          << " mm --> station " << output.getId()
                          << " (" << output.getName() << ")\n";
            }
}

std::vector<int> GasNetwork::topologicalSort(
    const std::unordered_map<int, CompressorStation>& stations,
    bool& hasCycle) const {
    std::unordered_map<int, int> indegree;
    std::unordered_map<int, std::vector<int>> graph;

    for (const auto& station : stations)
        indegree[station.first] = 0;

    for (const auto& connection : connections)
        for (const auto& input : connection.second)
            for (const auto& pipe : input.second) {
                graph[input.first].push_back(pipe.second);
                indegree[pipe.second]++;
            }

    std::priority_queue<int, std::vector<int>, std::greater<int>> ready;
    for (const auto& item : indegree)
        if (item.second == 0) ready.push(item.first);

    std::vector<int> result;
    while (!ready.empty()) {
        int stationId = ready.top();
        ready.pop();
        result.push_back(stationId);

        for (int nextStationId : graph[stationId]) {
            indegree[nextStationId]--;
            if (indegree[nextStationId] == 0)
                ready.push(nextStationId);
        }
    }

    hasCycle = result.size() != stations.size();
    return result;
}
// Старая версия Эдмондса-Карпа.
long long GasNetwork::calculateMaxFlowOld(
    int sourceId, int sinkId,
    const std::unordered_map<int, Pipe>& pipes) const {
    std::unordered_map<int, std::unordered_map<int, long long>> capacity;
    std::unordered_map<int, std::vector<int>> graph;

    for (const auto& connection : connections) {
        for (const auto& input : connection.second) {
            for (const auto& pipeItem : input.second) {
                auto pipe = pipes.find(pipeItem.first);
                if (pipe == pipes.end()) continue;

                int from = input.first;
                int to = pipeItem.second;
                capacity[from][to] += pipe->second.getCapacity();

                if (std::find(graph[from].begin(), graph[from].end(), to) ==
                    graph[from].end()) {
                    graph[from].push_back(to);
                    graph[to].push_back(from);
                }
            }
        }
    }

    std::unordered_map<int, std::unordered_map<int, long long>> residual =
        capacity;
    long long maxFlow = 0;

    while (true) {
        std::unordered_map<int, int> parent;
        std::queue<int> queue;
        queue.push(sourceId);
        parent[sourceId] = -1;

        while (!queue.empty() && parent.find(sinkId) == parent.end()) {
            int current = queue.front();
            queue.pop();

            for (int next : graph[current]) {
                if (parent.find(next) == parent.end() &&
                    residual[current][next] > 0) {
                    parent[next] = current;
                    queue.push(next);
                }
            }
        }

        if (parent.find(sinkId) == parent.end()) break;

        long long pathFlow = std::numeric_limits<long long>::max();
        for (int current = sinkId; current != sourceId;
             current = parent[current]) {
            int previous = parent[current];
            pathFlow = std::min(pathFlow, residual[previous][current]);
        }

        for (int current = sinkId; current != sourceId;
             current = parent[current]) {
            int previous = parent[current];
            residual[previous][current] -= pathFlow;
            residual[current][previous] += pathFlow;
        }

        maxFlow += pathFlow;
    }

    return maxFlow;
}

// Лекционная версия Эдмондса-Карпа.
double GasNetwork::calculateMaxFlowLecture(
    int sourceId, int sinkId,
    const std::unordered_map<int, Pipe>& pipes) const {
    std::unordered_map<int, std::unordered_map<int, double>> capacity;

    for (const auto& connection : connections)
        for (const auto& input : connection.second)
            for (const auto& pipeItem : input.second) {
                capacity[input.first][pipeItem.second] +=
                    pipes.at(pipeItem.first).getPerformance();
                capacity[pipeItem.second][input.first] += 0;
            }

    double maxFlow = 0;

    while (true) {
        std::unordered_map<int, int> parent;
        std::queue<int> ready;
        parent[sourceId] = sourceId;
        ready.push(sourceId);

        while (!ready.empty() && parent.count(sinkId) == 0) {
            int current = ready.front();
            ready.pop();

            for (const auto& edge : capacity[current]) {
                int next = edge.first;
                double residual = edge.second;
                if (residual > 0 && parent.count(next) == 0) {
                    parent[next] = current;
                    ready.push(next);
                }
            }
        }

        if (parent.count(sinkId) == 0) break;

        double bottleneck = std::numeric_limits<double>::infinity();
        for (int current = sinkId; current != sourceId;
             current = parent[current]) {
            int previous = parent[current];
            bottleneck = std::min(
                bottleneck, capacity[previous][current]);
        }

        for (int current = sinkId; current != sourceId;
             current = parent[current]) {
            int previous = parent[current];
            capacity[previous][current] -= bottleneck;
            capacity[current][previous] += bottleneck;
        }

        maxFlow += bottleneck;
    }

    return maxFlow;
}

// Старая версия алгоритма Дейкстры.
std::vector<int> GasNetwork::findShortestPathOld(
    int sourceId, int sinkId,
    const std::unordered_map<int, Pipe>& pipes,
    double& totalLength) const {
    std::unordered_map<int, std::vector<std::pair<int, int>>> graph;

    for (const auto& connection : connections) {
        for (const auto& input : connection.second) {
            for (const auto& pipe : input.second)
                graph[input.first].push_back({pipe.second, pipe.first});
        }
    }

    const double infinity = std::numeric_limits<double>::infinity();
    std::unordered_map<int, double> distance;
    std::unordered_map<int, int> parent;
    std::priority_queue<std::pair<double, int>,
        std::vector<std::pair<double, int>>,
        std::greater<std::pair<double, int>>> ready;

    distance[sourceId] = 0;
    ready.push({0, sourceId});

    while (!ready.empty()) {
        double currentDistance = ready.top().first;
        int current = ready.top().second;
        ready.pop();

        if (currentDistance > distance[current]) continue;
        if (current == sinkId) break;

        for (const auto& edge : graph[current]) {
            int next = edge.first;
            auto pipe = pipes.find(edge.second);
            if (pipe == pipes.end()) continue;

            double weight = pipe->second.getWeight();
            if (weight == infinity) continue;
            double newDistance = currentDistance + weight;

            if (distance.find(next) == distance.end() ||
                newDistance < distance[next]) {
                distance[next] = newDistance;
                parent[next] = current;
                ready.push({newDistance, next});
            }
        }
    }

    if (distance.find(sinkId) == distance.end()) {
        totalLength = infinity;
        return {};
    }

    std::vector<int> path;
    for (int current = sinkId;; current = parent[current]) {
        path.push_back(current);
        if (current == sourceId) break;
    }

    std::reverse(path.begin(), path.end());
    totalLength = distance[sinkId];
    return path;
}

// Лекционная версия алгоритма Дейкстры.
std::vector<int> GasNetwork::findShortestPathLecture(
    int sourceId, int sinkId,
    const std::unordered_map<int, Pipe>& pipes,
    const std::unordered_map<int, CompressorStation>& stations,
    std::vector<int>& pathPipeIds,
    double& totalLength) const {
    std::unordered_map<int, std::vector<std::pair<int, int>>> graph;

    for (const auto& connection : connections)
        for (const auto& input : connection.second)
            for (const auto& pipe : input.second) {
                if (!pipes.at(pipe.first).isRepairing())
                    graph[input.first].push_back({pipe.second, pipe.first});
            }

    const double infinity = std::numeric_limits<double>::infinity();
    std::unordered_map<int, double> distance;
    std::unordered_map<int, std::pair<int, int>> previous;

    for (const auto& station : stations)
        distance[station.first] = infinity;
    distance[sourceId] = 0;

    std::priority_queue<std::pair<double, int>,
        std::vector<std::pair<double, int>>,
        std::greater<std::pair<double, int>>> ready;

    ready.push({0, sourceId});

    while (!ready.empty()) {
        double currentDistance = ready.top().first;
        int current = ready.top().second;
        ready.pop();

        if (currentDistance > distance[current]) continue;
        if (current == sinkId) break;

        for (const auto& edge : graph[current]) {
            int next = edge.first;
            int pipeId = edge.second;
            double weight = pipes.at(pipeId).getWeight();
            double newDistance = currentDistance + weight;

            if (newDistance < distance[next]) {
                distance[next] = newDistance;
                previous[next] = {current, pipeId};
                ready.push({newDistance, next});
            }
        }
    }

    if (distance[sinkId] == infinity) {
        totalLength = infinity;
        pathPipeIds.clear();
        return {};
    }

    std::vector<int> path = {sinkId};
    pathPipeIds.clear();
    for (int current = sinkId; current != sourceId;
         current = previous[current].first) {
        path.push_back(previous[current].first);
        pathPipeIds.push_back(previous[current].second);
    }

    std::reverse(path.begin(), path.end());
    std::reverse(pathPipeIds.begin(), pathPipeIds.end());
    totalLength = distance[sinkId];
    return path;
}

std::ostream& operator<<(std::ostream& out, const GasNetwork& network) {
    out << network.connections.size() << '\n';
    for (const auto& connection : network.connections)
        for (const auto& input : connection.second)
            for (const auto& pipe : input.second)
                out << connection.first << ' ' << input.first << ' '
                    << pipe.first << ' ' << pipe.second << '\n';
    return out;
}

std::istream& operator>>(std::istream& in, GasNetwork& network) {
    int count;
    if (!(in >> count)) return in;
    if (count < 0) {
        in.setstate(std::ios::failbit);
        return in;
    }

    GasNetwork loadedNetwork;
    for (int i = 0; i < count; i++) {
        int connectionId, inputStationId, pipeId, outputStationId;
        if (!(in >> connectionId >> inputStationId >> pipeId >> outputStationId) ||
            connectionId <= 0 || inputStationId <= 0 || pipeId <= 0 ||
            outputStationId <= 0 || inputStationId == outputStationId ||
            loadedNetwork.isPipeUsed(pipeId) ||
            loadedNetwork.connections.find(connectionId) !=
                loadedNetwork.connections.end()) {
            in.setstate(std::ios::failbit);
            return in;
        }
        loadedNetwork.connections[connectionId][inputStationId][pipeId] =
            outputStationId;
        if (connectionId >= loadedNetwork.nextConnectionId)
            loadedNetwork.nextConnectionId = connectionId + 1;
    }

    network = loadedNetwork;
    return in;
}
