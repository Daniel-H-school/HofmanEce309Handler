// src/skills/dep_graph.cpp — YOU IMPLEMENT. Spec §6.2.

#include "skills/dep_graph.h"

bool DepGraph::add_node(const std::string& name) {
    //First checks if a node by this name already exists in the structure
    if (requires_.find(name) != requires_.end()){  //If the name is in data structure somewhere
        return false;   //Already exists; return false
    } else {
        requires_.insert({name, {}});    //Insert name in requires_ and required_by_ structures, with no ties
        required_by_.insert({name, {}}); 
        return true;
    }
}

//NOTE RECOMMENT THIS> ORIGINALLY REQUIRES_ AND REQUIRED_BY_ SWAPPED DUE TO DEFINITION CONFUSION
bool DepGraph::add_edge(const std::string& from, const std::string& to) {
    if (!has_node(from)){   //If the starting node does not exist
        return false;   //Return false
    } else if (requires_.find(from) != requires_.end()){  //If from exists in required_by_
        std::vector<std::string> vec = requires_.at(from);   //temporary variable for searching through this edge list
        for (std::string node : vec){  //For each node required by from
            if (node == to){    //If from -> to already exists
                return false;
            }
        }
    }
    //If not returned false by now, the from node is present, and this edge is not in the structure already
    requires_.at(from).push_back(to);    //From is required by To
    if (required_by_.find(to) == required_by_.end()){ //If To does not have any edges (or is not yet a node)
        required_by_.insert({to,{from}});  //To requires from
        return true;    //Inserted; true
    } else {  //Else if to is within requires_ already (and is a node)
        std::vector<std::string> reqs = required_by_.at(to);    //temp vector
        for (std::string node : reqs){      //For everything to reqiures
            if (node == from){      //If to requires from already exists (shouldn't given above)
                return false;   //Not inserted; false
            }
        }
    }
    //By now, requires_ has the node to, which does not currently require from
    required_by_.at(to).push_back(from);   //To requires from
    return true;    //Inserted; true
}

bool DepGraph::has_node(const std::string& name) const {
    if (requires_.find(name) != requires_.end()){ //If node in structure somewhere. Because of insert function, will be in both requires_ and required_by_, so only need to check one
        return true;    //Return true
    }
    return false;   //Else, return false
}

std::size_t DepGraph::node_count() const noexcept {
    return requires_.size();   //Returns number of nodes from hashmap holding them
}

const std::vector<std::string>& DepGraph::requirements(const std::string& name) const {
    // TODO: return the stored list; for an unknown name return a reference
    // to an empty vector that outlives the call (e.g. a function-local
    // static const).
    
    static const std::vector<std::string> emptyVec; //Empty vector for returning

    
    if (!has_node(name)){   //If the structure doesn't even have this node
        return emptyVec;  //Return an empty vector
    }

    return requires_.at(name);    //Return the requirements. They were inserted via pushbacks, so should be in addition order
}

bool DepGraph::order_from(const std::string& root, std::vector<std::string>* out,
                          std::string* error) const {
    // TODO: DFS with three colors (white / gray = on the current path /
    // black = finished). Spec §6.2 gives the exact error strings, and
    // Appendix D traces the diamond.
    // Clues:
    //  * Keep a vector<string> path of the gray nodes: push_back when a node
    //    turns gray, pop_back when it turns black. When an edge reaches a
    //    gray node x, the cycle is the part of path from x to the end, then
    //    x again. Check yourself with a>b, a>c, c>a: the answer is
    //    "cycle: a -> c -> a" (b is already finished and must not appear).
    //  * Append a node to *out when it turns BLACK (after its requirements),
    //    never when it turns gray.
    //  * Order of checks for each edge: missing node, then gray (cycle),
    //    then white (visit). Black: skip, that is not a cycle.
    //  * Separators are exactly " -> " (space, dash, greater-than, space).
    
    if (!has_node(root)){   //If the root node is not within data structure
        *error = ("unknown: " + root);    //Error message 
        return false;       //Return
    }

    std::unordered_map<std::string, int> color; //Stores the color of the nodes
    std::vector<std::string> path;  //Stores the current path

    //Uses recursive function defined in header file
    if (dfs(root,color,path,out,error)){    //If depth first search starting at this point succeeds
        return true;    //Return true -- output path set by helper function
    } else {            //If failed
        return false;   //Return false -- error message set by helper function
    }
}

std::vector<std::string> DepGraph::dependents(const std::string& name) const {
    // TODO: BFS over the reversed edges.
    // Clues:
    //  * Mark `name` itself as seen before you start, so a cycle can't add
    //    it to the result.
    //  * The order is by (distance, name). Easiest: sort each BFS level
    //    alphabetically before appending it. Sorting the whole result by
    //    name alone loses the nearest-first order.
    //  * std::queue<std::pair<std::string, int>> (node, distance) works, or
    //    process one level (a vector) at a time.
    std::queue<std::pair<std::string, int>> traversal;  //Queue for implemeneting layer-by-layer BFS
    std::vector<std::string> output;     //minHeap for constructing sorted output at the end
    std::unordered_map<std::string, int> visited;   //Hash map that holds which nodes have been visited, as well as their level
    if (!has_node(name)){   //If the structure does not even contain this node
        return output;  //Return the empty vector as output
    }
    traversal.push({name,0});   //Push to traversal queue
    visited.insert({name,0});   //Set as visited
    while (!traversal.empty()){ //While there are still nodes to traverse
        std::pair<std::string, int> curNode = traversal.front();
        traversal.pop();    //Pops out this node
        visited.insert({curNode.first,curNode.second});
        if (required_by_.find(curNode.first) != required_by_.end()){  //if the current node is required by anything (not always true)
            auto reqs = required_by_.at(curNode.first);   //Gets the vector of requirements
            std::sort(reqs.begin(), reqs.end());    //Sorts the requirements alphabetically. std::sort allowed by 7.3 for this use
            for (auto reqNode : reqs){    //For each node that requires curNode, in order 
                //From insertion logic, all nodes accessed will be considered part of structure 
                if (visited.find(reqNode) == visited.end()){    //IF this node requiring curNode not yet traversed
                    traversal.push({reqNode,curNode.second + 1});    //note that it has now been traversed, with the level being one plus the current level
                } 
                //If this node was visited before, skip it and move on
            }
        }
        if (curNode.first != name) output.push_back(curNode.first);    //Push this node to the output. Does not push the original name (not dependent on itself by rule)
    }
    return output;
}
