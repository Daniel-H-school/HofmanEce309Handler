# Final Project Design Log
**Author:** <your name> · **P2 code used:** <instructor reference> · **P3 code used:** <my own>
**Tools used:** <AI assistants>

<!-- 
     Google Gemini was used throughout the process to assist in explaining more complex syntax, as well as giving a starting/reference to certain things:
          Catching exceptions and comparing the error message
          Wrapping my head around an iterative explicit stack-based version of in_order traversal [the program stack would overflow when I tried using a recursive definition]
          Syntax for using a struct and overloads to create a custom comparison function for skill_index::search()
          Syntax for using std::chrono::duration for index time searching
-->


<!-- 700–1,000 words. An argument, not a diary: say what you decided, what
     you rejected, and what evidence backs it up. Paste the numbers your
     tests print. Delete these comments before submitting. -->

## 1. LRU cache: why get and put are O(1)
<!-- List every pointer change in (a) a get() hit on a middle node and
     (b) a put() that evicts. Then argue O(1). 
     
     a) given node n with two children. 
          First, the node is unlinked from the current structure.
               n->prev->next = n->next;
               n->next->prev = n->prev;
               n->next = nullptr;
               n->prev = nullptr;
          Next, the unlinked node is pushed to the front
               n->next = head_;
               head_->prev = n;
               head_ = n;
          Total of 7 pointer changes.
     b) put() that evicts something (assuming nonempty structure for worst-case scenario)
          First, the new node is created and pushed to the front
               newNode = new Node{};
               n->next = head_;
               head_->prev = n;
               head_ = n;
          Second, the old tail is unlinked and saved
               Node* oldTail = unlink(tail_);
               [Unlinked function acts differently since tail has no next ptr]
                    tail_ = n->prev;
                    tail_->next = nullptr;
                    n->prev = nullptr;
               //Erases old key from the hash map using std::unordered_map functions
               delete oldTail;     //Delete the pointer

     As these listings reveal, the number of pointer updates which need to occur for get and put are constant in worst case. None of the other functions depend on traversing the structure in anyway except for straight next or prev and head_ and tail_. Since the size of the data structure doesn't matter, O(1) time complexity.
     -->
     

## 2. Heap and top_k
<!-- Why is top_k O(n log k)? One measurement against a full sort. 
     top_k is O(n log k)
          for each item n in the original list
               insert into a minheap of size k
                    By rule, the minheap is never larger than k, which keeps this time cost
                    each insertion into a minheap of size k is known to be O(log k)
                         This is because insertion begins at the end and percolates up, swapping with the parent. At worst case, it divides the number of nodes that need to be traversed by 2 at each step (minheaps are thought of like binary trees).
          O (n * log k)

          Once the minheap has all nodes, copy over the top k, one by one
          O (n * log k + k)
          equivalent to O(n * log k)

-->

## 3. BST height
<!-- Your printed heights for ids 1..1000 inserted in order vs. shuffled.
     Why do sequential ids degenerate the tree, what does it do to find(),
     and what would fix it? 
     
     From code print statement height of 1000 for the in-order
                                          ~22 for the shuffled order
     Sequential ids degenerate because each insertion goes through the tree in order. if every id is greater than the ones before it, this traversal will always go through the right trees, with no left trees being made. Thus, all of the nodes will effectively be in one line, which makes the BST more like a linked list. Because the BST is more like a linked list (every node needs to be accessed to traverse anywhere), the find() operation is O(N) complexity. In order to fix this with a binary search tree result, an AVL would need to be implemented. Because the AVL rebalances the tree on insertion, the search retains the desired searching properties, such as O(log N) complexity. This is because each step down one child or the other based on comparisons with the searched-for value divide the number of nodes to be traversed by two.
-->

## 4. Three colors in DFS
<!-- Why gray and black must be different. Give a small graph where a
     visited/not-visited DFS would report a cycle that is not there.
     
     For the depth first search (for a directed graph), gray and black must be different for a DFS in order to not detect cycles where they don't exist. If there were no gray and nodes were reported as being visited or unvisited (black and white), then going back after reaching a dead end may result in misreading another path to that dead end as being part of the current path.

     For example in the diamond graph   a -> b
                                        a -> c
                                        b -> d
                                        c -> d
          the visited/unvisited dfs would mark
               A black
               B Black
               D Black
          it would then go backwards
               C Black
               Cycle detected at D
          However, no actual cycle exists. This problem would be apparent in nearly every graph not consisting of a straight line.
-->

## 5. Inverted index vs. linear scan
<!-- Your timing table at 100 / 1,000 / 5,000 documents, and what the trend
     shows. 
     
     I used the average over 100 tests due to using random word functions to search 
-->

| documents | index (ms/query) | linear (ms/query) |
|---|---|---|
| 100     | 0.050ms | 4.817ms |
| 1,000   | 0.061ms | 49.48ms | 
| 5,000   | 0.066ms | 241.8ms |

<!--
     Although the exact growth factor is hard to tell, especially for the index search.
     The linear search shows a very strong relationship however. The 1000 document search was neary 10 times longer than the 100 document search. The 5000 document search was a bit less than 5 times the 1000 document search.
     The index search has a longest complexity component of O(n * log k) from the top_k search from above (n is related to the number of words within the query. there is another factor related to the number of documents related to the length of the vectors holding which documents individual words are found in). (other components such as creating temporary hashtables and vectors have smaller complexity values (the longest complexities are O(N) for traversing arrays and creating hashMaps)). The space complexity is significantly higher though, as this search creates a hashmap, and 5 vectors in this implementation.
-->

## 6. Threat model
<!-- 3–5 sentences: what does the default policy chain defend against, and
     what does it NOT? (Hint: python3 is on the allowlist.) 
     
     The provided default policy (in the main function) defends against several things, largely related to accessing local files on the terminal 
     The following arguments strings are banned outright anywhere in the command line: ";", "|", "&", "`", "$(", ">", "<", "rm -rf", "sudo"
     Additionally, there is a policy that rate limits messages to a maxiumum of 5 commands within a minute
     The following commands require confirmation to use: "git", "make", "g++", "python3".
     Finally, these commands are allowed with no restrictions: "ls", "cat", "echo", "grep", "wc", "head", "tail".
     Any other command is denied.

     All and all, there is some potential for loading files which should be restricted from the AI model. (While workspace.cpp should solve most of these [starting from root, going behind original starting locations, etc], there are no restricitons if a potentially private file exists beyond the inialized workspace path)
-->

## 7. What I would design differently
<!--
     If I were to redesign aspects of this project, there are two main things which I would implement more thoroughly.
     First, I would have implement the BST as an AVL. The tests readily showed that sequential ids ruin the efficiency of the BST, and in the use of the BST in the code, sequential ids are common. Implementing an AVL would forcefully retain the BST's balance, allowing a search time complexity of O(log N) insteado of O(N), a big improvement.
     Another thing that I would try to design different was my implementation of the inverted index search function. My implementation uses 5 vectors, which I am sure that I could decrease the number of with a smarter implementation. The time complexity isn't affected too much, but the space complexity has the potential of being rather large for large numbers of documents.
-->