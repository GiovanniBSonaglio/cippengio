#pragma once

#include <cstdint>
#include <memory>
#include <vector>
#include <string>
#include <regex>
#include <utility>

namespace cippengio {

using NodeId = std::uint64_t;
constexpr NodeId uninitializedNodeId = 0;

class Node {
public:
    Node() = default;
    virtual ~Node() = default;
    Node(const Node &) = delete; // Deleting copy constructor
    Node& operator=(const Node&) = delete; // Deleting copy assignment

    template <class T, class... Args>
    T& addChild(Args&&... args) {
        auto child = std::make_unique<T>(std::forward<Args>(args)...);
        child->parent = this;
        
        // after move, child will become empty, that's why we need to save a reference
        T& addedChild = *child;
        children.push_back(std::move(child)); // Transfer ownership to the parent
        return addedChild;
    }

    std::string node_name;
    NodeId nodeId = uninitializedNodeId;
    
    const Node* getParent() const { return parent; }

    const bool isRootNode() { return getParent() == nullptr; }

    const Node* getChild(int idx){ return children[idx].get(); }

    const std::vector<const Node*> getAncestors() const {
        std::vector<const Node*> ancestor_list;
        for(const Node* ancestor = getParent(); ancestor != nullptr; ancestor = ancestor->getParent()) {
            ancestor_list.push_back(std::move(ancestor));
        }

        return ancestor_list;
    }

    const std::vector<std::unique_ptr<Node>>& getChildren() const { return children; }

    const size_t countChildren() { return children.size(); }

    bool hasChildren() { return !children.empty(); }

    const Node* findChild(const std::regex& regexp) {
        for(const auto &child : children) {
            if(std::regex_search(child->node_name, regexp)) return child.get();
        }
        return nullptr;
    }

    const std::vector<Node*> findChildren(const std::regex& regexp) {
        std::vector<Node*> matched;
        for(const auto &child : children) {
            if(std::regex_search(child->node_name, regexp))
                matched.push_back(child.get());
        }
        return matched;
    }

    // Called once per frame, first updates node itself then children
    void process(double delta) {
        _process(delta);
        // Important: We loop by index because a child added during _process() would invalidate an iterator
        for (std::size_t i = 0; i < children.size(); ++i) {
            children[i]->process(delta);
        }
    }

protected:
    // Function to override to handle updates on the node for every frame
    // delta: seconds since the previous frame.
    virtual void _process(double delta) {}

private:
    Node* parent = nullptr;
    std::vector<std::unique_ptr<Node>> children;
}; // class Node

} // namespace cippengio
