#pragma once

#include "morfey/dsp/dsp_module.h"
#include <memory>
#include <vector>
#include <unordered_map>

namespace Morfey {
namespace Engine {

/**
 * Node in the module graph
 */
struct Node
{
    int id;
    std::unique_ptr<DSP::DSPModule> module;
    bool bypassed;
    
    Node(int nodeId, std::unique_ptr<DSP::DSPModule> mod)
        : id(nodeId), module(std::move(mod)), bypassed(false)
    {
    }
};

/**
 * Connection between two nodes
 */
struct Connection
{
    int fromNode;
    int toNode;
    
    Connection(int from, int to)
        : fromNode(from), toNode(to)
    {
    }
};

/**
 * Graph of DSP modules with topological sorting for correct processing order
 */
class ModuleGraph
{
public:
    ModuleGraph();
    ~ModuleGraph();
    
    // Graph management
    int addNode(std::unique_ptr<DSP::DSPModule> module);
    void removeNode(int nodeId);
    
    bool connect(int fromNode, int toNode);
    void disconnect(int fromNode, int toNode);
    
    void setNodeBypassed(int nodeId, bool bypassed);
    bool isNodeBypassed(int nodeId) const;
    
    DSP::DSPModule* getModule(int nodeId);
    const DSP::DSPModule* getModule(int nodeId) const;
    
    // Processing order
    std::vector<int> getProcessingOrder() const;
    
    void clear();
    
private:
    std::unordered_map<int, std::unique_ptr<Node>> nodes_;
    std::vector<Connection> connections_;
    int nextNodeId_;
    
    bool hasConnection(int fromNode, int toNode) const;
    bool wouldCreateCycle(int fromNode, int toNode) const;
    std::vector<int> topologicalSort() const;
};

} // namespace Engine
} // namespace Morfey
