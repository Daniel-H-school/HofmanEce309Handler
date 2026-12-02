// include/skills/dep_graph.h
//
// YOU IMPLEMENT (src/skills/dep_graph.cpp). Spec §6.2.
//
// A directed graph of skill names. An edge from -> to means "from REQUIRES
// to" (to must be loaded before from). The provided SkillCatalog adds one
// node per skill and one edge per "requires:" entry.
//
// Any STL container is allowed for the adjacency lists and the visited /
// color marks (std::unordered_map, std::vector, std::queue, ...). The
// traversals themselves (DFS, BFS) are yours: no graph library.
//
// The PUBLIC interface is fixed. The PRIVATE section is yours.

#pragma once
#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>   //Used throughout for data structure
#include <algorithm>    //std::sort used for BFS alphabetical ties (Allowed by 7.3)
#include <queue>    //Used for BFS
#include <iostream>

class DepGraph {
public:
    // Adds a node. Returns false if it already exists.
    bool add_node(const std::string& name);

    // Adds the edge from -> to ("from requires to"). Returns false (and adds
    // nothing) if `from` is not a node, or the same edge already exists.
    // `to` does NOT need to be a node: a requirement on a skill that does
    // not exist is allowed here and reported later by order_from().
    bool add_edge(const std::string& from, const std::string& to);

    bool        has_node(const std::string& name) const;
    std::size_t node_count() const noexcept;

    // The direct requirements of `name`, in the order the edges were added.
    // Empty for an unknown name.
    const std::vector<std::string>& requirements(const std::string& name) const;

    // DEPTH-FIRST SEARCH. The load order for `root`: root and everything it
    // needs, directly or indirectly, each exactly once, every skill AFTER all
    // of its requirements (so root is last). Visit requirements in the order
    // the edges were added; the output is the DFS post-order.
    //
    // On success: returns true, *out = the order, *error untouched.
    // On failure: returns false, *error = exactly one of
    //   "unknown: <root>"                  root is not a node
    //   "missing: <x> (required by <y>)"   the DFS reached an edge y -> x
    //                                      and x is not a node
    //   "cycle: <a> -> <b> -> ... -> <a>"  the DFS reached an edge to a node
    //                                      that is still on the current DFS
    //                                      path; list that path from that
    //                                      node, then the node again
    // reporting the FIRST problem the DFS meets. *out is unspecified.
    // Example: a requires b, b requires c, c requires a; order_from("a")
    // fails with "cycle: a -> b -> c -> a".
    bool order_from(const std::string& root, std::vector<std::string>* out,
                    std::string* error) const;

    // BREADTH-FIRST SEARCH over the edges REVERSED. Every skill that
    // requires `name` directly or indirectly ("what breaks if I delete
    // name?"), nearest first: sorted by BFS distance, and alphabetically
    // within the same distance. Does not include `name` itself. Works even
    // if `name` is not a node (a missing requirement) or the graph has
    // cycles. Empty if nothing depends on it.
    std::vector<std::string> dependents(const std::string& name) const;

private:
    // ===== YOUR REPRESENTATION GOES HERE =====
    // A suggested start (change it if you like):
    std::unordered_map<std::string, std::vector<std::string>> requires_;     // node -> requirements
    std::unordered_map<std::string, std::vector<std::string>> required_by_;  // target -> nodes needing it
    // Clue: if you keep required_by_ for the BFS, add_edge must fill it too.
    // Clue: order_from() and the others are const, so requires_[name] does
    // not compile there ("discards qualifiers") - and it would insert a new
    // key anyway. Use requires_.find(name) and compare with requires_.end().
    // Clue: a recursive DFS helper needs a declaration here, e.g.
    //   bool dfs(const std::string& node, std::unordered_map<std::string, int>& color,
    //            std::vector<std::string>& path, std::vector<std::string>* out,
    //            std::string* error) const;
    // (or write it as a free function in an anonymous namespace in the .cpp).
    
    //Recursive helper function for order_from function
    //Implements a depth-first search
    bool dfs(const std::string& node, std::unordered_map<std::string, int>& color,
        std::vector<std::string>& path, std::vector<std::string>* out, std::string* error) const{
        if (color.find(node) == color.end()) color.insert({node,GRAY});    //If this node also not given a color yet (i.e. the root), address here
        for (std::string req : requirements(node)){ //For each requirement of this node
            if (!has_node(req)){   //If the node does not exist in this structure
                *error = ("missing: " + req + " (required by " + node + ")");   //Error message
                return false;   //Return before further recursion
            }
            if (color.find(req) == color.end()){    //If this required node has not yet been assigned a color
                color.insert({req, WHITE});           //Insert the color as white before going through logic
            }
            if (color.at(req) == GRAY){ //If this requirement is gray, it is on current path, meaning there must be an infinite cycle somewhere
                for (std::string n : path){ //For each node in this path
                    if (n == req){ //Once the cycle has been found. Cycle must end logically with this current req
                        error->clear(); //Clears whatever was in the error from this for loop before the actual cycle begins
                        *error = ("cycle: " + n + " -> ");  //Starts the string formatting
                    } else {
                        *error += (n + " -> ");
                    }
                }
                //At the end of the path is this looked at requirement
                *error += (node + " -> " + req); //Finishes error message
                return false;   //Returns
            } else if (color.at(req) == WHITE){    //If this node is white, it has been seen but not yet visited
                color.at(node) = GRAY;  //Set the color of this node
                path.push_back(node);   //push this node to the current path
                if (dfs(req, color, path, out, error)){ //Recursively looks at this requirement as the next node -- DFS, then continues here after
                    //If this passed, nodes past this point should have been updated correctly
                    path.pop_back();    //Pop from the path before addressing next edges
                    continue;   //Can continue
                } else {
                    return false;   //Return false. The error message is already loaded up
                }
            } else if (color.at(req) == BLACK){ //If this node has already been finished processing entirely, it must be the end of another path and have no dependencies
                continue;   //Skip and move on
            }
        }
        //Once everything on this node has been processed and no more nodes need to be checked
        //  and there hasn't yet been an error, than the dfs here is a success
        out->push_back(node);   //Push this node onto the output vector (post order)
        color.at(node) = BLACK; //Set this node's color for future reference
        return true;
    }

    //Enum for better reading code for color-based dfs. White = 0, gray = 1, black = 2
    enum {
        WHITE,
        GRAY,
        BLACK
    };

    
};
