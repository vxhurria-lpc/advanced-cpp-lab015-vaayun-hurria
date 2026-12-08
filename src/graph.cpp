#include "project/graph.h"

#include <algorithm>
#include <queue>
#include <stack>
#include <unordered_set>

Graph::Graph() = default;

bool Graph::empty() const noexcept {
    return adjacency_.empty();
}

std::size_t Graph::vertexCount() const noexcept {
    return adjacency_.size();
}

std::size_t Graph::edgeCount() const noexcept {
    std::size_t count = 0;
    for (const auto& [vertex, neighbors] : adjacency_) {
        count += neighbors.size();
    }
    return count;
}

bool Graph::addVertex(const Vertex& vertex) {
    return adjacency_.emplace(vertex, std::vector<Vertex>()).second;
}

bool Graph::addEdge(const Vertex& from, const Vertex& to, int weight) {
    addVertex(from);
    addVertex(to);

    if (containsEdge(from, to)) {
        return false;
    }

    adjacency_[from].push_back(to);
    weights_[{from, to}] = weight;
    return true;
}

bool Graph::removeVertex(const Vertex& vertex) {
    auto it = adjacency_.find(vertex);
    if (it == adjacency_.end()) {
        return false;
    }

    for (const auto& neighbor : it->second) {
        weights_.erase({vertex, neighbor});
    }

    adjacency_.erase(it);

    for (auto& [from, neighbors] : adjacency_) {
        auto neighborIt = std::find(neighbors.begin(), neighbors.end(), vertex);
        if (neighborIt != neighbors.end()) {
            weights_.erase({from, vertex});
            neighbors.erase(neighborIt);
        }
    }

    return true;
}

bool Graph::removeEdge(const Vertex& from, const Vertex& to) {
    auto it = adjacency_.find(from);
    if (it == adjacency_.end()) {
        return false;
    }

    auto& neighbors = it->second;
    auto neighborIt = std::find(neighbors.begin(), neighbors.end(), to);
    if (neighborIt == neighbors.end()) {
        return false;
    }

    
    neighbors.erase(neighborIt);
    weights_.erase({from, to});
    return true;
}

bool Graph::containsVertex(const Vertex& vertex) const {
    return adjacency_.find(vertex) != adjacency_.end();
}

bool Graph::containsEdge(const Vertex& from, const Vertex& to) const {
    return weights_.find({from, to}) != weights_.end();
}

std::vector<Graph::Vertex> Graph::neighbors(const Vertex& vertex) const {
    auto it = adjacency_.find(vertex);
    if (it == adjacency_.end()) {
        return {};
    }
    return it->second;
}

int Graph::weight(const Vertex& from, const Vertex& to) const {
    auto it = weights_.find({from, to});
    if (it == weights_.end()) {
        throw std::out_of_range("Edge does not exist" + from + " -> " + to);
    }
    return it->second;
}

std::vector<Graph::Vertex> Graph::vertices() const {
    std::vector<Vertex> result;
    for (const auto& [vertex, _] : adjacency_) {
        result.push_back(vertex);
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::vector<std::pair<Graph::Vertex, Graph::Vertex>> Graph::edges() const {
    std::vector<std::pair<Vertex, Vertex>> result;
    for (const auto& [from, neighbors] : adjacency_) {
        for (const auto& to : neighbors) {
            result.emplace_back(from, to);
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::vector<Graph::Vertex> Graph::bfs(const Vertex& start) const {
    std::vector<Vertex> result;

    if (!containsVertex(start)) {
        return result;
    }

    std::unordered_set<Vertex> visited;
    std::queue<Vertex> queue;
    queue.push(start);

    while (!queue.empty()) {
        Vertex current = queue.front();
        queue.pop();
        result.push_back(current);

        for (const auto& next : adjacency_.at(current)) {
            
            if (visited.insert(next).second) {
                queue.push(next);
            }
        }
        
    }

    return result;
}

std::vector<Graph::Vertex> Graph::dfs(const Vertex& start) const {
    std::vector<Vertex> result;

    if(!containsVertex(start)) {
        return result;
    }

    std::unordered_set<Vertex> visited;
    std::stack<Vertex> stack;
    stack.push(start);

    while (!stack.empty()) {
        Vertex current = stack.top();
        stack.pop();

        if (!visited.insert(current).second) {
            continue;
        }

        result.push_back(current);

        const auto& neighbors = adjacency_.at(current);
        for (auto it = neighbors.rbegin(); it != neighbors.rend(); ++it)
        {
            if (visited.find(*it) == visited.end()) {
                stack.push(*it);
            }
        }
    }

    return result;
}

bool Graph::hasPath(const Vertex& from, const Vertex& to) const {
    if (!containsVertex(from) || !containsVertex(to)) {
        return false;
    }

    if (from == to) {
        return true;
    }

    std::unordered_set<Vertex> visited;
    std::stack<Vertex> stack;
    stack.push(from);

    while (!stack.empty()) {
        Vertex current = stack.top();
        stack.pop();

        for (const auto& neighbor : adjacency_.at(current)) {
            if (neighbor == to) {
                return true;
            }
            if (visited.insert(neighbor).second) {
                stack.push(neighbor);
            }
        }
    }

    return false;
}

std::vector<Graph::Vertex> Graph::shortestPath(const Vertex& from, const Vertex& to) const {
    if (!containsVertex(from) || !containsVertex(to)) {
        return {};
    }

    if (from == to) {
        return {from};
    }

    using Entry = std::pair<long long, Vertex>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> heap;

    std::unordered_map<Vertex, long long> distances;
    std::unordered_map<Vertex, Vertex> previous;

    distances[from] = 0;
    heap.push({0, from});

    while (!heap.empty()) {
        auto [currentDistance, currentVertex] = heap.top();
        heap.pop();

        if (currentDistance > distances[currentVertex]) {
            continue;
        }

        if (currentVertex == to) {
            break;
        }

        for (const auto& next : adjacency_.at(currentVertex)) {
            long long edgeWeight = currentDistance + weights_.at({currentVertex, next});
            auto it = distances.find(next);
            if (it == distances.end() || edgeWeight < it->second) {
                distances[next] = edgeWeight;
                previous[next] = currentVertex;
                heap.push({edgeWeight, next});
            }
        }
    }

    if (distances.find(to) == distances.end()) {
        return {};
    }

    std::vector<Vertex> path;
    for (Vertex at = to; ; at = previous.at(at)) {
        path.push_back(at);
        if (at == from) {
            break;
        }
    }

    std::reverse(path.begin(), path.end());
    return path;
}
