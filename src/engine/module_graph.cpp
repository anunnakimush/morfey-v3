#include "morfey/engine/module_graph.h"
#include <algorithm>
#include <queue>
#include <unordered_set>

namespace Morfey {
namespace Engine {

ModuleGraph::ModuleGraph()
    : nextNodeId_(0)
{
}

ModuleGraph::~ModuleGraph()
{
    clear();
}

int ModuleGraph::addNode(std::unique_ptr<DSP::DSPModule> module)
{
    int nodeId = nextNodeId_++;
    nodes_[nodeId] = std::make_unique<Node>(nodeId, std::move(module));
    return nodeId;
}

void ModuleGraph::removeNode(int nodeId)
{
    // Remove all connections involving this node
    connections_.erase(
        std::remove_if(connections_.begin(), connections_.end(),
            [nodeId](const Connection& conn) {
                return conn.fromNode == nodeId || conn.toNode == nodeId;
            }),
        connections_.end()
    );
    
    nodes_.erase(nodeId);
}

bool ModuleGraph::connect(int fromNode, int toNode)
{
    // Validate nodes exist
    if (nodes_.find(fromNode) == nodes_.end() || nodes_.find(toNode) == nodes_.end())
        return false;
    
    // Prevent self-loops
    if (fromNode == toNode)
        return false;
    
    // Check if connection already exists
    if (hasConnection(fromNode, toNode))
        return false;
    
    // Check for cycles
    if (wouldCreateCycle(fromNode, toNode))
        return false;
    
    connections_.emplace_back(fromNode, toNode);
    return true;
}

void ModuleGraph::disconnect(int fromNode, int toNode)
{
    connections_.erase(
        std::remove_if(connections_.begin(), connections_.end(),
            [fromNode, toNode](const Connection& conn) {
                return conn.fromNode == fromNode && conn.toNode == toNode;
            }),
        connections_.end()
    );
}

void ModuleGraph::setNodeBypassed(int nodeId, bool bypassed)
{
    auto it = nodes_.find(nodeId);
    if (it != nodes_.end())
    {
        it->second->bypassed = bypassed;
    }
}

bool ModuleGraph::isNodeBypassed(int nodeId) const
{
    auto it = nodes_.find(nodeId);
    return (it != nodes_.end()) ? it->second->bypassed : false;
}

DSP::DSPModule* ModuleGraph::getModule(int nodeId)
{
    auto it = nodes_.find(nodeId);
    return (it != nodes_.end()) ? it->second->module.get() : nullptr;
}

const DSP::DSPModule* ModuleGraph::getModule(int nodeId) const
{
    auto it = nodes_.find(nodeId);
    return (it != nodes_.end()) ? it->second->module.get() : nullptr;
}

std::vector<int> ModuleGraph::getProcessingOrder() const
{
    return topologicalSort();
}

void ModuleGraph::clear()
{
    connections_.clear();
    nodes_.clear();
    nextNodeId_ = 0;
}

bool ModuleGraph::hasConnection(int fromNode, int toNode) const
{
    return std::find_if(connections_.begin(), connections_.end(),
        [fromNode, toNode](const Connection& conn) {
            return conn.fromNode == fromNode && conn.toNode == toNode;
        }) != connections_.end();
}

bool ModuleGraph::wouldCreateCycle(int fromNode, int toNode) const
{
    // Use BFS to check if there's a path from toNode to fromNode
    // If such path exists, adding fromNode->toNode would create a cycle
    
    std::unordered_set<int> visited;
    std::queue<int> q;
    q.push(toNode);
    visited.insert(toNode);
    
    while (!q.empty())
    {
        int current = q.front();
        q.pop();
        
        if (current == fromNode)
            return true;
        
        // Find all nodes that current connects to
        for (const auto& conn : connections_)
        {
            if (conn.fromNode == current && visited.find(conn.toNode) == visited.end())
            {
                visited.insert(conn.toNode);
                q.push(conn.toNode);
            }
        }
    }
    
    return false;
}

std::vector<int> ModuleGraph::topologicalSort() const
{
    // Kahn's algorithm for topological sort
    std::vector<int> result;
    
    if (nodes_.empty())
        return result;
    
    // Calculate in-degree for each node
    std::unordered_map<int, int> inDegree;
    for (const auto& [id, node] : nodes_)
    {
        inDegree[id] = 0;
    }
    
    for (const auto& conn : connections_)
    {
        inDegree[conn.toNode]++;
    }
    
    // Queue of nodes with in-degree 0
    std::queue<int> zeroInDegree;
    for (const auto& [id, degree] : inDegree)
    {
        if (degree == 0)
            zeroInDegree.push(id);
    }
    
    // Process nodes
    while (!zeroInDegree.empty())
    {
        int current = zeroInDegree.front();
        zeroInDegree.pop();
        result.push_back(current);
        
        // Reduce in-degree for neighbors
        for (const auto& conn : connections_)
        {
            if (conn.fromNode == current)
            {
                inDegree[conn.toNode]--;
                if (inDegree[conn.toNode] == 0)
                    zeroInDegree.push(conn.toNode);
            }
        }
    }
    
    // If result doesn't contain all nodes, there's a cycle (shouldn't happen due to validation)
    return result;
}

} // namespace Engine
} // namespace Morfey
