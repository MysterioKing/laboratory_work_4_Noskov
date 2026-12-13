#pragma once

#include <iostream>
#include <unordered_map>
#include <vector>

#include "CompressorStation.h"
#include "Pipe.h"

class GasNetwork {
private:
    // connection ID -> input station ID -> pipe ID -> output station ID
    std::unordered_map<int,
        std::unordered_map<int, std::unordered_map<int, int>>> connections;
    int nextConnectionId = 1;

public:
    bool connect(int pipeId, int inputStationId, int outputStationId);
    bool disconnect(int connectionId);
    bool isPipeUsed(int pipeId) const;
    bool isStationUsed(int stationId) const;
    const std::unordered_map<int,
        std::unordered_map<int, std::unordered_map<int, int>>>&
        getConnections() const;

    void print(const std::unordered_map<int, Pipe>& pipes,
               const std::unordered_map<int, CompressorStation>& stations) const;

    std::vector<int> topologicalSort(
        const std::unordered_map<int, CompressorStation>& stations,
        bool& hasCycle) const;

    long long calculateMaxFlowOld(
        int sourceId, int sinkId,
        const std::unordered_map<int, Pipe>& pipes) const;

    double calculateMaxFlowLecture(
        int sourceId, int sinkId,
        const std::unordered_map<int, Pipe>& pipes) const;

    std::vector<int> findShortestPathOld(
        int sourceId, int sinkId,
        const std::unordered_map<int, Pipe>& pipes,
        double& totalLength) const;

    std::vector<int> findShortestPathLecture(
        int sourceId, int sinkId,
        const std::unordered_map<int, Pipe>& pipes,
        const std::unordered_map<int, CompressorStation>& stations,
        std::vector<int>& pathPipeIds,
        double& totalLength) const;

    friend std::ostream& operator<<(std::ostream& out,
                                    const GasNetwork& network);
    friend std::istream& operator>>(std::istream& in,
                                    GasNetwork& network);
};
