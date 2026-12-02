// tests/final/test_final.cpp — YOUR TEST SUITE (spec §8).
//
// You need at least 20 tests. The 8 examples below are given and count:
//   Memory  (4): heap, lru, bst, ctx
//   Policy  (2): pol x2
//   Skills  (2): graph, index
// Write at least 12 more of your own, covering the list in spec §8.
// Name tests <area>_<what> with the areas heap, lru, bst, ctx, pol, graph,
// index, so the summary groups them.
//
//   ./build/test_final              run everything
//   ./build/test_final lru_         only tests whose names start with lru_
//   ./build/test_final =lru_evicts_least_recently_used    one test, exactly
//   ./build/test_final --list       list test names
//
// If a sanitizer error (ASan/UBSan) aborts the run, the tests after it do
// not run: rerun the failing test alone with =its_name and read the FIRST
// stack frame that is in your own file.
//
// CHECK_EQ(a, b) prints both values when it fails (vectors too), so prefer
// it over CHECK(a == b).
//
// Helpers you can use (tests/test_helpers.h): TempDir, write_text,
// write_skill, FixedPolicy, ScriptedConfirmer, LinesInput, StringOutput,
// parse_ok, args1. ManualClock is in policy/policy.h.

#include "../mini_test.h"
#include "../test_helpers.h"

#include "memory/context_builder.h"
#include "memory/memory_index.h"
#include "memory/memory_store.h"
#include "policy/policies.h"
#include "policy/policy_chain.h"
#include "skills/dep_graph.h"
#include "skills/skill_catalog.h"
#include "skills/skill_index.h"
#include "util/lru_cache.h"
#include "util/min_heap.h"

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include <random>

// =========================================================================
// Memory — 4 examples
// =========================================================================

//Tests functionality with rare empty heap cases. Makes sure program doesn't crash
TEST(heap_empty_operations){
    MinHeap<int> h;
    CHECK_EQ(h.size(),std::size_t{0});  //Checks that size is zero
    CHECK_EQ(h.empty(), true);          //Checks taht the heap recognizes itself as empty
    int errorCatch = 0;
    try {
        h.top();    //Checks that you can't access elements of an empty heap
    } catch (const std::exception& e) {
        std::string error = e.what();
        if (error.compare("Attempted Access of Empty Minheap") == 0)       
        errorCatch++;   //Increments a flag variable
    }
    try {
        h.pop();
    } catch (const std::exception& e){
        std::string error = e.what();
        if (error.compare("Attempted Access of Empty Minheap") == 0) 
        errorCatch += 2;
    }
    CHECK_EQ(errorCatch, 3);    //Checks that both accessing out of bounds errors were caught
}
// Example 1 (heap): items come back smallest first, duplicates included.
TEST(heap_pops_in_order) {
    MinHeap<int> h;
    for (int x : {5, 1, 4, 1, 3}) h.push(x);
    CHECK_EQ(h.size(), std::size_t{5});
    CHECK_EQ(h.top(), 1);
    std::vector<int> got;
    while (!h.empty()) got.push_back(h.pop());
    CHECK_EQ(got, (std::vector<int>{1, 1, 3, 4, 5}));
}

TEST(heap_clear_and_manual_empty){
    MinHeap<int> h;
    for (int i = 0; i < 100; i++){  //Adds a hundred things to the heap
        h.push(i);
    }

    while (!h.empty()){ //Pops everything to test emptiness
        h.pop();
    }
    CHECK_EQ(h.empty(), true);  //Double checks that it is empty
    int errFlag = 0;
    try {
        h.top();
    } catch (const std::exception& e){
        std::string error = e.what();
        if (error.compare("Attempted Access of Empty Minheap") == 0)
        errFlag++;
    }
    CHECK_EQ(h.size(), std::size_t{0});  //Checks the size function
    CHECK_EQ(errFlag, 1);   //Checks that an emptied still counts as empty, as before

    for (int i = 0; i < 100; i++){  //Pushes another 100 objects to the heap
        h.push(i);
    }
    h.clear();  //Tries the clear function
    CHECK_EQ(h.size(), std::size_t{0});      //Checks that size is 0
    CHECK_EQ(h.empty(), true);  //Checks that heap is empty
}

//Boundary conditions for top_k function
TEST(heap_top_k_empty_edge_cases){
    std::vector<int> v;
    std::vector<int> empty = top_k(v,10);
    std::vector<int> emptyCheck = {};
    CHECK_EQ(empty, emptyCheck);
    empty = top_k(v,0);
    CHECK_EQ(empty, emptyCheck);
    for (int i = 0; i < 10; i++){
        v.push_back(i);
    }
    empty = top_k(v,0);
    CHECK_EQ(empty, emptyCheck);
}

//Expected top_k behavior
TEST(heap_top_k_Expected_small_result){
    std::vector<int> v;
    for (int x : {5,16,9,17,351,32,1512,523,61,32,4,61,9,9,0,1231}) {
        v.push_back(x); 
    }
    std::vector<int> smallCheck = top_k(v,5);
    std::vector<int> largeCheck = top_k(v,12);
    std::vector<int> overSizedCheck = top_k(v,100);
    CHECK_EQ(smallCheck, (std::vector<int>{1512,1231,523,351,61}));
    CHECK_EQ(largeCheck, (std::vector<int>{1512,1231,523,351,61,61,32,32,17,16,9,9}));
    CHECK_EQ(overSizedCheck, (std::vector<int>{1512,1231,523,351,61,61,32,32,17,16,9,9,9,5,4,0}));
}

//Comparison with built-in sort function in time and use
TEST(heap_large_scale_sort_comparison){
    std::vector<int> v;
    for (int i = 0; i < 10000; i++){    //10,000 entries
        v.push_back(std::rand());   //Inserts a random number to the end
    }
    SteadyClock clock;  //Creates a steady clock for printing out time lengths
    double startK = clock.now_seconds();
    std::vector<int> topTenK = top_k(v,10);    //Takes top 10 items
    double endK = clock.now_seconds();
    double kTime = endK - startK;

    double startSort = clock.now_seconds();
    std::sort(v.begin(), v.end());
    double endSort = clock.now_seconds();
    double sortTime = endSort - startSort;

    std::cout << "std::sort time: " << sortTime << "s" << std::endl;
    std::cout << "top_k time: " << kTime << "s" << std::endl;
    CHECK_EQ(kTime < sortTime, true);   //Checks that top_k function is faster than sort
    
    std::vector<int> topTen;
    for (std::size_t i = v.size() - 1; i >= v.size() - 10; i--){
        topTen.push_back(v[i]); //Pushes back the top 10 indeces for the sorted array
    }

    CHECK_EQ(topTen, topTenK);  //Checks that both sorts correctly sort the data
}

TEST(lru_empty_cases){
    LruCache<std::string, int> c(0);
    c.put("DON'T PUT ME", 12);
    CHECK_EQ(c.contains("DON'T PUT ME"), false); //Should not contain this value since capacity is zero
    CHECK_EQ(c.size(), std::size_t{0});      //Should be empty
    CHECK_EQ(c.capacity(), std::size_t{0});  //Should have no capacity
    CHECK_EQ(c.get("can't find"), nullptr); //Should safely return nullptr before looking
    CHECK_EQ(c.erase(std::string{"n"}), false);  //Shouldn't be able to erase nonexistant data
    CHECK_EQ(c.keys_mru_to_lru(), std::vector<std::string>{});    //Should return an empty vector if using this function
    c.~LruCache();   //Destructor should run smoothly

    LruCache<std::string, int> almostEmpty(1);  //Capacity of one cache to test remove cases with one capacity
    almostEmpty.put("Put Me!", 1);
    CHECK_EQ(almostEmpty.erase("Put Me!"), true);  //Should successfully erase this
    CHECK_EQ(almostEmpty.size(), std::size_t{0});      //Size should now be 0
    CHECK_EQ(almostEmpty.keys_mru_to_lru(), std::vector<std::string>{});    //Should return an empty vector if using this function
}

TEST(lru_put_on_existing_key){
    LruCache<std::string, int> c(4);
    c.put("a",1);
    c.put("b",2);
    c.put("b",3);
    c.put("b",4);
    REQUIRE(c.size()==2);   //Checks proper size
    CHECK_EQ(*c.get("b"),4);    //Checks that the value gets overridden
    CHECK_EQ(c.stats().evictions,std::size_t{0});    //Nothing should be evicted
    CHECK_EQ(c.stats().hits,std::size_t{1});         //Should only register one hit with the get function
}

TEST(lru_stats){
    LruCache<std::string, int> c(5);
    c.put("a",1); c.put("b",2); c.put("c",3); c.put("d",4); c.put("e",5);   //Put 5 keys in the cache
    c.put("NEW",10);    //Should evict the least used ("a")
    c.put("b",100);     //Should not evict the duplicate key
    c.get("a");         //Should miss, as a has been evicted
    c.get("NEW");       //Should hit
    c.put("NEW2",90);   //Should evict the new least used ("c")
    c.get("c");         //Should miss
    c.get("d");         //Should hit
    CHECK_EQ(c.stats().evictions, std::size_t{2});
    CHECK_EQ(c.stats().misses,std::size_t{2});
    CHECK_EQ(c.stats().hits,std::size_t{2});
}

// Example 2 (lru): the least recently USED entry is evicted, and get()
// counts as a use.
TEST(lru_evicts_least_recently_used) {
    LruCache<std::string, int> c(2);
    c.put("a", 1);
    c.put("b", 2);
    REQUIRE(c.get("a") != nullptr);   // "a" is now the most recent
    c.put("c", 3);                    // full: "b" must go
    CHECK(c.contains("a"));
    CHECK(!c.contains("b"));
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"c", "a"}));
    CHECK_EQ(c.stats().evictions, std::size_t{1});
}

TEST(lru_get_refreshes_recency){
    LruCache<std::string, int> c(10);
    for (int i = 0; i < 10; i++){           //Puts ten items in the cache, a-j
        c.put(std::to_string(i),i);
    }
    CHECK_EQ(c.keys_mru_to_lru(),(std::vector<std::string>{"9","8","7","6","5","4","3","2","1","0"}));  //Checks that insertion puts at most recently used position
    c.get("1");
    c.get("3");
    c.get("4");
    CHECK_EQ(c.keys_mru_to_lru(),(std::vector<std::string>{"4","3","1","9","8","7","6","5","2","0"}));  //Checks proper reordering
}

TEST(lru_erasing){
    LruCache<std::string, int> c(5);
    c.put("tail",1); c.put("b",2); c.put("c",3); c.put("d",4); c.put("head",5);   //Put 5 keys in the cache
    c.erase("head");    //Erases head
    REQUIRE(c.size() == 4);
    CHECK_EQ(c.keys_mru_to_lru(),(std::vector<std::string>{"d","c","b","tail"}));
    c.erase("tail");    //Erases tail
    REQUIRE(c.size() == 3);
    CHECK_EQ(c.keys_mru_to_lru(),(std::vector<std::string>{"d","c","b"}));
    c.erase("c");       //Erases something in the middle
    REQUIRE(c.size() == 2);
    CHECK_EQ(c.keys_mru_to_lru(),(std::vector<std::string>{"d","b"}));
    //Erasing near-empty values covered earlier
}

//Test for niche empty cases
TEST(bst_empty_cases){
    MemoryIndex t;
    CHECK_EQ(t.find(0),nullptr);    //Checks return type of find with empty bst
    CHECK_EQ(t.remove(0),false);    //Checks correct return type of remove with empty bst
    CHECK_EQ(t.size(), std::size_t{0});          //Checks size = 0
    CHECK_EQ(t.height(), std::size_t{0});        //Checks max height = 0
    std::vector<std::uint64_t> ids;
    t.for_each_in_order([&](const MemoryRecord& r) {ids.push_back(r.id);});
    t.clear();                                                  //Checks that clear function doesn't crash
}

//Tests removals of leafs (except for root)
TEST(bst_remove_leaf){
    MemoryIndex t;
    for (std::uint64_t id : {10,5,15,12,17}) REQUIRE(t.insert(MemoryRecord{id, "m" + std::to_string(id)})); //Insert several nodes
    t.remove(5);
    //vector of ids for comparison
    std::vector<std::uint64_t> ids;
    t.for_each_in_order([&](const MemoryRecord& r) {ids.push_back(r.id);});
    CHECK_EQ(ids, (std::vector<std::uint64_t>{10,12,15,17}));   //Check removal of leaf
    t.remove(12);   
    ids.clear();
    t.for_each_in_order([&](const MemoryRecord& r) {ids.push_back(r.id);});
    CHECK_EQ(ids, (std::vector<std::uint64_t>{10,15,17}));      //Check removal of leaf
    CHECK_EQ(t.size(),std::size_t{3});   //Check size after removals
}

//Tests removal logic for one child cases, excluding root
TEST(bst_remove_one_child){
    MemoryIndex t;
    for (std::uint64_t id : {25,12,8,6,18,13,30,26,27,32,39}) REQUIRE(t.insert(MemoryRecord{id, "m" + std::to_string(id)}));    //Inserts several nodes
    //Creates 4 separate one child cases:
    //  8,6 is ll
    //  18,13 is rl
    //  26,27 is lr
    //  32,39 is rr
    t.remove(8);
    t.remove(18);
    t.remove(26);
    t.remove(32);
    std::vector<std::uint64_t> ids;
    t.for_each_in_order([&](const MemoryRecord& r) {ids.push_back(r.id);});
    CHECK_EQ(ids, (std::vector<std::uint64_t>{6,12,13,25,27,30,39}));   //Check shape after removals
    CHECK_EQ(t.size(),std::size_t{7});   //Check size after removals
}

// Example 3 (bst): removing a node with two children keeps the tree sorted,
// keeps every other record, and lowers size() by exactly one.
TEST(bst_remove_two_children) {
    MemoryIndex t;
    for (std::uint64_t id : {50, 30, 70, 60, 80}) REQUIRE(t.insert(MemoryRecord{id, "m" + std::to_string(id)}));
    REQUIRE(t.remove(70));
    std::vector<std::uint64_t> ids;
    t.for_each_in_order([&](const MemoryRecord& r) { ids.push_back(r.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{30, 50, 60, 80}));
    CHECK(t.find(70) == nullptr);
    REQUIRE(t.find(80) != nullptr);
    CHECK_EQ(t.find(80)->text, std::string("m80"));
    CHECK_EQ(t.size(), std::size_t{4});
}

//Tests removal logic for removing the root node, both with and without a deeper tree
TEST(bst_remove_root){
    MemoryIndex t;
    t.insert(MemoryRecord{1,"1"});  //Inserts a root and nothing else
    t.remove(1);    //Remove the sole node which is the root
    std::vector<std::uint64_t> ids;
    t.for_each_in_order([&](const MemoryRecord& r) { ids.push_back(r.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{}));  //Checks that ids is empty
    CHECK_EQ(t.size(), std::size_t{0});  //Checks that size is empty

    //Inserts nodes for a left one child case at root
    for (std::uint64_t id : {50, 30, 20, 33}) REQUIRE(t.insert(MemoryRecord{id, "m" + std::to_string(id)}));
    t.remove(50);
    ids.clear();
    t.for_each_in_order([&](const MemoryRecord& r) { ids.push_back(r.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{20,30,33}));  //Check root was removed correctly
    CHECK_EQ(t.size(), std::size_t{3});  //Check size

    //Inserts nodes for a right one child case at root
    t.clear();
    for (std::uint64_t id : {50, 60, 55, 65}) REQUIRE(t.insert(MemoryRecord{id, "m" + std::to_string(id)}));
    t.remove(50);
    ids.clear();
    t.for_each_in_order([&](const MemoryRecord& r) { ids.push_back(r.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{55,60,65}));  //Check root was removed correctly
    CHECK_EQ(t.size(), std::size_t{3});  //Checks size

    //Inserts nodes for a two child case with successor logic
    t.clear();
    for (std::uint64_t id : {50, 40, 60, 55, 65}) REQUIRE(t.insert(MemoryRecord{id, "m" + std::to_string(id)}));
    t.remove(50);
    ids.clear();
    t.for_each_in_order([&](const MemoryRecord& r) { ids.push_back(r.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{40,55,60,65}));   //Check root was removed correctly
    CHECK_EQ(t.size(), std::size_t{4});
}

//Tests height with known resultss
TEST(bst_height_determined){
    MemoryIndex t;
    for (std::uint64_t id : {25,12,6,9,8,7,30,27,32,31,45,44,50}) REQUIRE(t.insert(MemoryRecord{id, "m" + std::to_string(id)}));
    //Correct height from 25->12->6->9->8->7 = 6
    CHECK_EQ(t.height(),std::size_t{6}); //Checks correct height

    t.remove(9);    //Removes two nodes from left side to make right side taller
    t.remove(8);
    CHECK_EQ(t.height(),std::size_t{5}); //Checks correct height from right path
}

//Prints height for random and unbalanced trees
TEST(bst_height_comparison){
    MemoryIndex t;
    MemoryIndex t2;
    for (std::uint64_t i = 0; i < 1000; i++){
        REQUIRE(t.insert(MemoryRecord{i, std::to_string(i)}));  //Insert sequentially
        REQUIRE(t2.insert(MemoryRecord{(std::uint64_t) std::rand(), std::to_string(i)}));    //Insert random values
    }    
    CHECK_EQ(t.size(), std::size_t{1000});  //Checks both sizes are 1000
    CHECK_EQ(t.size(), std::size_t{1000});  
    std::cout << "Height unbalanced: " << t.height() << std::endl;
    std::cout << "Height random: " << t2.height() << std::endl;
}

//Checks memory select_context for empty context vectors, empty budgets, and empty keeps
TEST(ctx_empty_cases) {
    std::vector<ContextItem> emptyVector;
    ContextPlan p = select_context(emptyVector,10,10);
    CHECK_EQ(p.keep, std::vector<std::size_t>{});       //Checks empty vector
    CHECK_EQ(p.total_tokens, std::size_t{0});           //Checks lack of total tokens
    CHECK_EQ(p.over_budget, false);                     //Checks that isn't over budget

    emptyVector.push_back({Role::Assistant,10,false});
    //Empty vector now has one item
    ContextPlan p2 = select_context(emptyVector,0,0);   //Since budget is zero, and nothing is marked to be kept, should be an empty context plan
    CHECK_EQ(p.keep, std::vector<std::size_t>{});       //Checks that nothing is kept
    CHECK_EQ(p.total_tokens, std::size_t{0});           //Checks lack of total tokens
    CHECK_EQ(p.over_budget, false);                     //Checks that it stays under budget
}

// Example 4 (ctx): the worked example in spec §4.4.
TEST(ctx_spec_example) {
    std::vector<ContextItem> items{
        {Role::System, 10, false},     // 0  protected
        {Role::User, 10, false},       // 1
        {Role::Assistant, 10, false},  // 2  dropped 3rd (oldest assistant)
        {Role::Tool, 10, false},       // 3  dropped 1st
        {Role::Assistant, 10, false},  // 4
        {Role::Tool, 10, false},       // 5  dropped 2nd
        {Role::User, 10, false},       // 6  recent: protected
        {Role::Assistant, 10, false}}; // 7  recent: protected
    ContextPlan p = select_context(items, 50, 2);
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 1, 4, 6, 7}));
    CHECK_EQ(p.total_tokens, std::size_t{50});
    CHECK(!p.over_budget);
}

//Test for a few shortcuts regarding all tokens being under budget and all tokens being considered recent
TEST(ctx_shortcuts){
    std::vector<ContextItem> items {
        {Role::System, 10, false},
        {Role::User, 10, false},
        {Role::Assistant, 10, false}};
    ContextPlan p1 = select_context(items,40,0);    //When total budget is greater than total tokens
    ContextPlan p2 = select_context(items,30,0);    //When total budget is equal to total tokens
    ContextPlan p3 = select_context(items,0,4);     //When more than all items are considered recent
    ContextPlan p4 = select_context(items,0,3);     //When exactly all items are considered recent 
    ContextPlan p5 = select_context(items,30,3);    //When multiple cases are true
    
    CHECK_EQ(p1.keep, (std::vector<std::size_t>{0,1,2}));   //Checks that all vectors successfully added everything
    CHECK_EQ(p2.keep, (std::vector<std::size_t>{0,1,2}));
    CHECK_EQ(p3.keep, (std::vector<std::size_t>{0,1,2}));
    CHECK_EQ(p4.keep, (std::vector<std::size_t>{0,1,2}));
    CHECK_EQ(p5.keep, (std::vector<std::size_t>{0,1,2}));

    CHECK_EQ(p1.total_tokens, std::size_t{30}); //Checks all of the sizes
    CHECK_EQ(p2.total_tokens, std::size_t{30});
    CHECK_EQ(p3.total_tokens, std::size_t{30});
    CHECK_EQ(p4.total_tokens, std::size_t{30});
    CHECK_EQ(p5.total_tokens, std::size_t{30});

    CHECK(!p1.over_budget); //Shouldn't be over budget
    CHECK(!p2.over_budget); //Shouldn't be over budget
    CHECK(p3.over_budget);  //Should be over budget
    CHECK(p4.over_budget);  //Should be over budget
    CHECK(!p5.over_budget); //Shouldn't be over budget
}

//Tests ctx budget works with multiple token sizes
TEST(ctx_budget_multiple_tokens){
    std::vector<ContextItem> items {
        {Role::System, 5, false},
        {Role::User, 10, false},
        {Role::Assistant, 15, false},
        {Role::User, 20, false},
        {Role::Assistant, 25, false}    //Total tokens = 75
    };
    ContextPlan p1 = select_context(items,70,10);   //Should select all items and be over budget
    ContextPlan p2 = select_context(items,75,10);   //Should select all items and be exactly on budget
    ContextPlan p3 = select_context(items,50,1);    //Should be able to stay under budget through selection process
    ContextPlan p4 = select_context(items,49,1);    //Should be able to stay under budget by making a sacrifice in what to take

    CHECK(p1.over_budget);      //Checks that p1 is correctly over budget
    CHECK(!p2.over_budget);     //Checks that p2 is correctly under budget
    CHECK(!p3.over_budget);
    CHECK(!p4.over_budget);

    CHECK_EQ(p3.total_tokens, std::size_t{50}); //75 (total) - 15 = 60 - 10 = 50 
    CHECK_EQ(p4.total_tokens, std::size_t{30}); //75 (total) - 15 = 60 - 10 = 50 - 20 = 30
}

//Tests ctx keeps expected order
TEST(ctx_survival_order){
    std::vector<ContextItem> items {
        {Role::System, 10, false},      //System message -> kept
        {Role::User, 10, false},        //Less recent than other user -> lost
        {Role::Assistant, 10, false},   //Next least important message ->lost
        {Role::User, 10, false},        //More recent -> kept
        {Role::Assistant, 10, true},    //Pinned message -> kept
        {Role::Tool, 10, false},        //Least important message -> lost
        {Role::User,10,false},          //Most recent 2 -> kept
        {Role::Assistant,10,false}      //Most recent 2 -> kept
    };
    ContextPlan p = select_context(items,50,2); //Should select according to top logic
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0,3,4,6,7}));  //Keeps as expected
    CHECK_EQ(p.total_tokens, std::size_t{50});  //Should have this many tokens
    CHECK(!p.over_budget);  //Should be on budget
}

//Tests Over budget for complicated removal setup
TEST(ctx_over_budget){
    std::vector<ContextItem> items {
        {Role::System, 10, false},      //System message -> kept
        {Role::User, 10, false},        //Less recent than other user -> lost
        {Role::Assistant, 10, false},   //Next least important message ->lost
        {Role::User, 10, false},        //More recent -> kept
        {Role::Assistant, 10, true},    //Pinned message -> kept
        {Role::Tool, 10, false},        //Least important message -> lost
        {Role::User,10,false},          //Most recent 2 -> kept
        {Role::Assistant,10,false}      //Most recent 2 -> kept
    };    
    ContextPlan p1 = select_context(items, 30, 3);  //Should overburden the budget with too much recency
    ContextPlan p2 = select_context(items, 10, 0);  //Should overburden the budget with system and pinned messages

    CHECK_EQ(p1.keep, (std::vector<std::size_t>{0,4,5,6,7}));   //Should keep all these
    CHECK_EQ(p1.total_tokens, std::size_t{50}); //Checks correct number of tokens
    CHECK(p1.over_budget);  //Should be over budget

    CHECK_EQ(p2.keep, (std::vector<std::size_t>{0,4}));    //Should only keep system and pinned messages
    CHECK_EQ(p2.total_tokens, std::size_t{20});
    CHECK(p2.over_budget);  //Should be over budget
}

// =========================================================================
// Policy — 2 examples
// =========================================================================

//Tests empty cases for the four policy types
TEST(pol_empty_cases){
    AllowlistPolicy emptyA(std::vector<std::string>{});       //Empty allowlist policy
    ArgumentPatternPolicy emptyP(std::vector<std::string>{}); //Empty argument pattern policy
    ConfirmPolicy emptyC(std::vector<std::string>{});         //Empty confirm policy
    ManualClock clock(0);           //Manual clock initialized to zero for rate limit policy
    RateLimitPolicy emptyCl(0,0, clock);    //Empty (as empty as it can get) ratelimit policy

    CommandRequest sampleRequest{"Allow me", std::vector<std::string>{"Arga","Argb"}, "id=10"};
    CommandRequest emptyRequest{"",std::vector<std::string>{},""};
    CHECK_EQ(emptyA.evaluate(sampleRequest).kind, Decision::Kind::Deny); //Nothing on allow list: deny
    CHECK_EQ(emptyA.evaluate(emptyRequest).kind, Decision::Kind::Deny);  //Nothing on allow list: deny

    CHECK_EQ(emptyP.evaluate(sampleRequest).kind, Decision::Kind::Allow);   //No patterns in deny list: allow
    CHECK_EQ(emptyP.evaluate(emptyRequest).kind, Decision::Kind::Allow);    //No patterns in deny list: allow

    CHECK_EQ(emptyC.evaluate(sampleRequest).kind, Decision::Kind::Allow);   //No programs on request list: Allow
    CHECK_EQ(emptyC.evaluate(emptyRequest).kind, Decision::Kind::Allow);    //No programs on request list: Allow

    CHECK_EQ(emptyCl.evaluate(sampleRequest).kind, Decision::Kind::Deny);   //bandwidth is zero: Denies every request
    CHECK_EQ(emptyCl.evaluate(emptyRequest).kind, Decision::Kind::Deny);    //  
}

//Allow list allow/deny
TEST(pol_allow_list_cases){
    AllowlistPolicy a(std::vector<std::string>{"Allow Me", "2nd","Third"});
    CommandRequest denyRequest{"Deny Me",std::vector<std::string>{"Args"},"id=0"};
    CommandRequest allowRequest{"Allow Me", std::vector<std::string>{"Args"},"id=1"};
    CommandRequest allowDownTheLineRequest{"Third",std::vector<std::string>{"Args"},"id=2"};

    CHECK_EQ(a.evaluate(denyRequest).kind, Decision::Kind::Deny);
    CHECK_EQ(a.evaluate(allowRequest).kind, Decision::Kind::Allow);
    CHECK_EQ(a.evaluate(allowDownTheLineRequest).kind, Decision::Kind::Allow);
}

//ArgumentPattern Blacklist allow/deny
TEST(pol_argument_pattern_poliicy_cases){
    ArgumentPatternPolicy p(std::vector<std::string>{"deny","don't do","123 xyz"});
    CommandRequest allowRequest{"Allow Me", std::vector<std::string>{"allow", "123abc"}, "id=0"};
    CommandRequest deny1stArgs{"Deny Me", std::vector<std::string>{"deny","This ok"}, "id=1"};
    CommandRequest denyLaterArgs{"Deny Me 2", std::vector<std::string>{"fine", "alright", "don't do"}, "id=2"};
    CommandRequest denySplitNames{"Deny Me 123", std::vector<std::string>{"xyz", "other arg"}, "id=3"};

    CHECK_EQ(p.evaluate(allowRequest).kind, Decision::Kind::Allow);
    CHECK_EQ(p.evaluate(deny1stArgs).kind, Decision::Kind::Deny);
    CHECK_EQ(p.evaluate(denyLaterArgs).kind, Decision::Kind::Deny);
    CHECK_EQ(p.evaluate(denySplitNames).kind, Decision::Kind::Deny);
}

//Confirm Policy Ask/Allow
TEST(pol_confirm_policy_cases){
    ConfirmPolicy c(std::vector<std::string>{"Ask Me!", "number 2", "3"});
    CommandRequest allowRequest{"Allow Me", std::vector<std::string>{"args"},"id=0"};
    CommandRequest askRequest{"Ask Me!", std::vector<std::string>{"args"},"id=1"};
    CommandRequest askLater{"3", std::vector<std::string>{"args"},"id=2"};

    CHECK_EQ(c.evaluate(allowRequest).kind, Decision::Kind::Allow);
    CHECK_EQ(c.evaluate(askRequest).kind, Decision::Kind::Ask);
    CHECK_EQ(c.evaluate(askLater).kind, Decision::Kind::Ask);
}

// Example 5 (pol): the sliding window. A request exactly `window` seconds
// after an allowed one no longer counts it.
TEST(pol_rate_limit_window_boundary) {
    ManualClock clock(100);
    RateLimitPolicy p(2, 10.0, clock);   // at most 2 per 10 s
    CommandRequest req;
    req.program = "ls";
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 100
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 101
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Decision::Kind::Deny);    // t = 102: two in the window
    clock.advance(8);
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 110: 100 has left (110 - 100 = 10)
    CHECK(p.tracked() <= 2u);
}

TEST(pol_chain_empty_cases){
    PolicyChain emptyChain;
    CommandRequest sampleRequest{"Sample",std::vector<std::string>{"Example"},"id=0"};
    CommandRequest emptyRequest;

    CHECK(!emptyChain.add(nullptr));    //Deny addition of nullptr child that could gum up the works

    CHECK_EQ(emptyChain.evaluate(sampleRequest).kind, Decision::Kind::Deny);    //Deny evaluation with no children
    CHECK_EQ(emptyChain.evaluate(emptyRequest).kind, Decision::Kind::Deny);
    CHECK_EQ(emptyChain.evaluate(sampleRequest).policy, "chain");       //Checks correct policy for denial
}

//Being denied on one policy denies entire request, even if allowed on earlier policy
TEST(pol_chain_precedence){
    PolicyChain pChain;
    pChain.add(std::make_unique<AllowlistPolicy>(std::vector<std::string>{"Allowed Here"}));
    pChain.add(std::make_unique<ArgumentPatternPolicy>(std::vector<std::string>{"Not", "Allowed Here"}));
    CommandRequest allowDeny{"Allowed Here",std::vector<std::string>{"Not","Allowed Here"}, "id=0"};
    Decision d = pChain.evaluate(allowDeny);
    CHECK_EQ(d.kind,Decision::Kind::Deny);  //Checks that it denies this request
    CHECK_EQ(d.policy, "patterns");     //Checks that the right thing denies it
}

// Example 6 (pol): first Deny wins and later policies are not asked; with no
// Deny, the FIRST Ask is returned unchanged.
TEST(pol_chain_first_deny_stops_first_ask_wins) {
    auto ask1 = std::make_unique<FixedPolicy>(Decision::Kind::Ask, "ask1");
    auto ask2 = std::make_unique<FixedPolicy>(Decision::Kind::Ask, "ask2");
    PolicyChain chain;
    REQUIRE(chain.add(std::make_unique<FixedPolicy>(Decision::Kind::Allow, "ok")));
    REQUIRE(chain.add(std::move(ask1)));
    REQUIRE(chain.add(std::move(ask2)));
    CommandRequest req;
    req.program = "git";
    Decision d = chain.evaluate(req);
    CHECK(d.kind == Decision::Kind::Ask);
    CHECK_EQ(d.policy, std::string("ask1"));

    auto deny = std::make_unique<FixedPolicy>(Decision::Kind::Deny, "no");
    auto after = std::make_unique<FixedPolicy>(Decision::Kind::Allow, "after");
    FixedPolicy* after_ptr = after.get();   // still valid: the chain owns it now
    REQUIRE(chain.add(std::move(deny)));
    REQUIRE(chain.add(std::move(after)));
    d = chain.evaluate(req);
    CHECK(d.kind == Decision::Kind::Deny);
    CHECK_EQ(d.policy, std::string("no"));
    CHECK_EQ(after_ptr->calls, 0);     // never evaluated: the chain stopped at the Deny
}

TEST(pol_chain_nested){
    PolicyChain parent;
    auto child = std::make_unique<PolicyChain>();
    PolicyChain* rawChild = child.get();
    child->add(std::make_unique<AllowlistPolicy>(std::vector<std::string>{"Allow Me!","before"}));
    child->add(std::make_unique<ArgumentPatternPolicy>(std::vector<std::string>{"deny this"}));
    
    REQUIRE(parent.add(std::move(child)));

    parent.add(std::make_unique<AllowlistPolicy>(std::vector<std::string>{"after","Allow Me!"}));
    CommandRequest allowThisChild{"before",std::vector<std::string>{"Hello"},"id=0"};
    CommandRequest denyThisChild{"Allow Me!", std::vector<std::string>{"deny this"},"id=1"};
    CommandRequest allowThisParent{"Allow Me!",std::vector<std::string>{"a"},"id=2"};

    Decision d1 = parent.evaluate(allowThisChild);      //Will be allowed by child but not parent chain
    Decision d1_1 = rawChild->evaluate(allowThisChild);     //Double checks that it was allowed by child
    Decision d2 = parent.evaluate(denyThisChild);       //Denied by child
    Decision d3 = parent.evaluate(allowThisParent);     //Allowed all the way through

    CHECK_EQ(d1.kind, Decision::Kind::Deny);    //Should deny from the parent
    CHECK_EQ(d1_1.kind, Decision::Kind::Allow); //Should be allowed by the child
    
    CHECK_EQ(d2.kind, Decision::Kind::Deny);   //Should be denied by child
    
    CHECK_EQ(d3.kind, Decision::Kind::Allow);   //Allowed all the way through
}




// =========================================================================
// Skills — 2 examples
// =========================================================================

//Tests all applicable functions without any nodes in place
TEST(graph_empty_functions){   
    DepGraph empty;
    CHECK(!empty.has_node("a")); //Empty should have no node, but not crash for looking even if empty
    CHECK_EQ(empty.node_count(), std::size_t{0});   //Checks that empty has no size

    CHECK(!empty.add_edge("to", "from"));   //Checks that the function returns false when the requirement (from) is not present

    CHECK_EQ(empty.requirements("a"), std::vector<std::string> {}); //Checks that nodes have no requirements
    
    std::vector<std::string> emptyOut;
    std::string errorMessage;
    CHECK(!empty.order_from("a",&emptyOut,&errorMessage));    //Order_from should return false since the root node is not present
    CHECK_EQ(errorMessage,"unknown: a"); //Correct return message for missing root
    //Output doesn't matter if error is reported
    
    emptyOut = empty.dependents("a");   //Dependents function
    CHECK_EQ(emptyOut,std::vector<std::string>{});  //Checks that output is correctly empty
}

//Tests the add logic for adding nodes and edges, as well as trying to add duplicate nodes and edges
TEST(graph_add_nodes_and_edges){
    DepGraph g;
    for (const char* n : {"a", "b", "c", "d"}) REQUIRE(g.add_node(n));  //These nodes must be added without error
    CHECK(!g.add_node("a"));    //Should not add this node since another by this name already exists

    CHECK(!g.add_edge("n/a", "a")); //Should not add this edge
    CHECK_EQ(g.dependents("b"), std::vector<std::string> {});    //Checks that the edge wasn't added internally

    CHECK(g.add_edge("a","b")); //Adds edges correctly
    CHECK(g.add_edge("b","c"));
    CHECK(g.add_edge("c","d"));

    CHECK(!g.add_edge("a","b"));    //Checks that this edge is not added
    CHECK_EQ(g.dependents("b"), std::vector<std::string>{"a"});  //Checks that the duplicate edge was not added internally

    CHECK(g.add_edge("a", "e"));    //Allows adding edge to a destination that doesn't yet exist
    CHECK(!g.add_edge("e", "a"));   //Disallows adding edge from a source that doesn't yet exist
    CHECK(!g.add_edge("a","e"));    //Disallows duplicate edge even with nonexistant end point
    CHECK_EQ(g.requirements("a"), (std::vector<std::string>{"b","e"}));  //Checks that the duplicate edge waasn't inserted internally
}

//Tests a few shapes for the order_from and dependents() functions
TEST(graph_order_shapes){
    DepGraph chain;     //Will implement a simple chain structure for ease
    DepGraph circle;    //Will implement a circle structure for testing cycle
    DepGraph nodes;     //Will implement a few pockets of unconnected nodes
    DepGraph rand;      //Will implement a hand-selected complex structure

    for (const char* n : {"a","b","c","d","e","f","g"}){    //Each structure has 7 nodes
        REQUIRE(chain.add_node(n));
        REQUIRE(circle.add_node(n));
        REQUIRE(nodes.add_node(n));
        REQUIRE(rand.add_node(n));
    }

    //For output consistency for dfs, things are inputted in alphabetical order
    REQUIRE(chain.add_edge("a","b"));   //Chain structure a -> b -> c -> d -> e -> g
    REQUIRE(chain.add_edge("b","c"));
    REQUIRE(chain.add_edge("c","d"));
    REQUIRE(chain.add_edge("d","e"));
    REQUIRE(chain.add_edge("e","f"));
    REQUIRE(chain.add_edge("f","g"));
    std::vector<std::string> chainOrder;
    std::string chainError;

    REQUIRE(circle.add_edge("a","b"));  //Circle structure is chain structure that meets back up at a
    REQUIRE(circle.add_edge("b","c"));
    REQUIRE(circle.add_edge("c","d"));
    REQUIRE(circle.add_edge("d","e"));
    REQUIRE(circle.add_edge("e","f"));
    REQUIRE(circle.add_edge("f","g"));
    REQUIRE(circle.add_edge("g","a"));
    std::vector<std::string> circleOrder;
    std::string circleError;

    REQUIRE(nodes.add_edge("a","b"));   //Nodes are scattered a -> b, c, d -> e -> f, g
    REQUIRE(nodes.add_edge("d","e"));
    REQUIRE(nodes.add_edge("e","f"));
    REQUIRE(nodes.add_edge("f","d"));
    std::vector<std::string> nodesOrder;
    std::string nodesError;

    REQUIRE(rand.add_edge("a","c"));    //Nodes are connected strangely, but there are no loops as everything travels down to g and e
    REQUIRE(rand.add_edge("a","e"));
    REQUIRE(rand.add_edge("a","g"));
    REQUIRE(rand.add_edge("b","d"));
    REQUIRE(rand.add_edge("c","d"));
    REQUIRE(rand.add_edge("c","g"));
    REQUIRE(rand.add_edge("d","e"));
    REQUIRE(rand.add_edge("d","f"));
    REQUIRE(rand.add_edge("f","g"));
    std::vector<std::string> randOrder;
    std::string randError;

    REQUIRE(chain.order_from("a",&chainOrder,&chainError)); //Checks that the order from goes through correctly and doesn't error
    CHECK_EQ(chainOrder,(std::vector<std::string>{"g","f","e","d","c","b","a"}));   //Checks output for correct dfs
    chainOrder = chain.dependents("g"); //Checks dependents function from behind
    CHECK_EQ(chainOrder, (std::vector<std::string>{"f","e","d","c","b","a"}));

    REQUIRE(!circle.order_from("a",&circleOrder,&circleError)); //Should fail because of cycle
    CHECK_EQ(circleError,"cycle: a -> b -> c -> d -> e -> f -> g -> a");    //Correct error message. Cycles are in alphabetical order, wheereas the order_from is postorder dfs
    circleOrder = circle.dependents("g");    //Checks dependends function from behind in bfs. Works with cycles
    CHECK_EQ(circleOrder, (std::vector<std::string>{"f","e","d","c","b","a"})); //Should not include its own node, even with a cycle

    REQUIRE(nodes.order_from("a",&nodesOrder,&nodesError));     //Should allow
    CHECK_EQ(nodesOrder, (std::vector<std::string>{"b","a"}));  //Output path here
    nodesOrder.clear();
    REQUIRE(nodes.order_from("c",&nodesOrder,&nodesError));     //Should allow, despite c being isolated
    CHECK_EQ(nodesOrder, (std::vector<std::string>{"c"}));
    nodesOrder.clear();
    REQUIRE(!nodes.order_from("d",&nodesOrder,&nodesError));    //Shouldn't allow, cycle
    CHECK_EQ(nodesError,"cycle: d -> e -> f -> d"); //Cycles are in alphabetical order
    nodesOrder = nodes.dependents("a");
    CHECK_EQ(nodesOrder, (std::vector<std::string>{}));  
    nodesOrder.clear();
    nodesOrder = nodes.dependents("c");
    CHECK_EQ(nodesOrder, std::vector<std::string>{});   //Should be an empty vector since nothing dpeends on c
    nodesOrder.clear();
    nodesOrder = nodes.dependents("d");
    CHECK_EQ(nodesOrder, (std::vector<std::string>{"f","e"}));

    REQUIRE(rand.order_from("a",&randOrder, &randError));   //Should allow
    CHECK_EQ(randOrder, (std::vector<std::string>{"e","g","f","d","c","a"}));   //a does not "see" b via requirements
    randOrder.clear();
    randOrder = rand.dependents("g");
    CHECK_EQ(randOrder, (std::vector<std::string>{"a","c","f","d","b"}));   //bfs from g dependencies, (does not depend on e)
    randOrder.clear();
    randOrder = rand.dependents("e");
    CHECK_EQ(randOrder, (std::vector<std::string>{"a","d","b","c"}));   //bfs from e dependencies
}   

//Tests what happens when a missing node is found in the order_from function
//  as well as with dependents
TEST(graph_order_missing_nodes){
    DepGraph g;
    g.add_node("a");        //Adds one node
    g.add_edge("a","b");    //Adds an edge to a node that does not yet exist
    std::vector<std::string> output;
    std::string error;
    REQUIRE(!g.order_from("a",&output, &error));    //Should error due to misssing node
    CHECK_EQ(error, "missing: b (required by a)");  //Error message
}

//Tests what happens with more complicated cycle conditions
//Specifically, two node cycles working and nested cycles failing at first detection
TEST(graph_order_advanced_cycles){
    DepGraph twoNodeCycle;
    DepGraph multiCycle;
    
    REQUIRE(twoNodeCycle.add_node("a"));
    REQUIRE(twoNodeCycle.add_node("b"));
    REQUIRE(twoNodeCycle.add_edge("a","b"));    // a <-> b. The type of cycle created from bidirectionality
    REQUIRE(twoNodeCycle.add_edge("b","a"));    //  Somewhat illogical given what we're implemented, but possible
    std::vector<std::string> output;
    std::string error;

    CHECK(!twoNodeCycle.order_from("a",&output,&error));    //Should fail due to cycle
    CHECK_EQ(error, "cycle: a -> b -> a");  //Correct error message
    output.clear();
    output = twoNodeCycle.dependents("b");  //Checks that dependent function doesn't break
    CHECK_EQ(output, std::vector<std::string>{"a"});

    for (const char * n : {"a","b","c","d","e"}) REQUIRE(multiCycle.add_node(n));   //Add a bunch of nodes
    REQUIRE(multiCycle.add_edge("a","b"));  //First cycle, circle around all nodes
    REQUIRE(multiCycle.add_edge("b","c"));
    REQUIRE(multiCycle.add_edge("c","d"));
    REQUIRE(multiCycle.add_edge("d","e"));
    REQUIRE(multiCycle.add_edge("e","a"));

    REQUIRE(multiCycle.add_edge("c","e"));  //Second cycle, short c -> e -> b -> c
    REQUIRE(multiCycle.add_edge("e","b"));  

    output.clear();
    error.clear();
    CHECK(!multiCycle.order_from("a",&output, &error)); //Should fail due to one cycle or the other
    CHECK_EQ(error, "cycle: a -> b -> c -> d -> e -> a"); //This error shoots first because the cycle is seen first. This is because of dfs and insertion order
    output.clear();
    output = multiCycle.dependents("e");
    CHECK_EQ(output, (std::vector<std::string>{"c","d","b","a"}));  //check dependents to better understand structure and make sure loops don't persist there
}

// Example 7 (graph): post-order load order, and a cycle message that lists
// only the nodes still on the DFS path (b is already finished).
//Implements a diamond structure in part
TEST(graph_order_and_cycle_message) {
    DepGraph g;
    for (const char* n : {"a", "b", "c", "d"}) g.add_node(n);
    REQUIRE(g.add_edge("a", "b"));   // a requires b
    REQUIRE(g.add_edge("a", "c"));
    REQUIRE(g.add_edge("b", "d"));
    REQUIRE(g.add_edge("c", "d"));   // diamond: d is reached twice, but it is not a cycle

    std::vector<std::string> order;
    std::string error;
    REQUIRE(g.order_from("a", &order, &error));
    CHECK_EQ(order, (std::vector<std::string>{"d", "b", "c", "a"}));

    g.add_edge("c", "a");   // now a -> c -> a is a cycle
    CHECK(!g.order_from("a", &order, &error));
    CHECK_EQ(error, std::string("cycle: a -> c -> a"));
}

//Tests empty cases of the skill_index functions
TEST(index_empty_cases){
    SkillIndex emptyIx;
    CHECK_EQ(emptyIx.word_count(),std::size_t{0});  //Checks that the index is correctly empty
    CHECK_EQ(emptyIx.postings("Word"),nullptr); //Checks that requesting postings on the empty index doesn't crash and returns a nullptr
    CHECK_EQ(emptyIx.search("query of words",2), std::vector<std::size_t>{});   //Checks that searching doesn't crash on empty index
}

//Tests adding nonunique words to document numbers only including each doc once
//  also tests logic of adding things with duplicate document numbers,
//  even though logically, repeat document ids should not occur.
TEST(index_adding_duplicates){
    SkillIndex duplicates;
    duplicates.add(0,"one two three one three three two three four");   //Adds with duplicate words
    duplicates.add(1, "one two three four");
    duplicates.add(2, "one one one one");
    duplicates.add(3, "four three three one");
    CHECK_EQ(duplicates.word_count(), std::size_t{4});    //Four total words
    CHECK_EQ(*duplicates.postings("one"), (std::vector<std::size_t>{0,1,2,3})); //one is in all four docs
    CHECK_EQ(*duplicates.postings("two"),(std::vector<std::size_t>{0,1}));      //two is only in first two
    CHECK_EQ(*duplicates.postings("three"),(std::vector<std::size_t>{0,1,3}));  //three is only in these 3
    CHECK_EQ(*duplicates.postings("four"),(std::vector<std::size_t>{0,1,3}));   //four is only in these 3

    duplicates.add(0,"repetition one"); //Adds more text with a document
    CHECK_EQ(duplicates.word_count(),std::size_t{5});   //Now an extra word
    CHECK_EQ(*duplicates.postings("one"),(std::vector<std::size_t>{0,1,2,3,0}));    //In search logic, the duplicate zeroes here work. 
    CHECK_EQ(*duplicates.postings("repetition"),std::vector<std::size_t>{0});
    CHECK_EQ(duplicates.search("one two three four",3),(std::vector<std::size_t>{0,1,3})); //Confirms that search function still works even with duplicate docid
}

//Tests indeex search with edge cases
//  regularly trying to search an empty index tested earlier
TEST(index_search_edge_cases){
    SkillIndex testIndex;
    testIndex.add(0,"one");
    testIndex.add(1,"two three");
    testIndex.add(2,"one three four");
    testIndex.add(3, "one two four");
    CHECK_EQ(testIndex.search("",3),(std::vector<std::size_t>{})); //With empty query, all scores will be < 1, so should return nothing
    CHECK_EQ(testIndex.search("five",3),(std::vector<std::size_t>{}));  //Similar story with a query that contains no words found in documents
    CHECK_EQ(testIndex.search("one",5),(std::vector<std::size_t>{0,2,3}));  //Works with an overly high k value
    CHECK_EQ(testIndex.search("one",0),std::vector<std::size_t>{}); //Returns empty vector if told to select 0
}

// Example 8 (index): rank by number of distinct query words; ties go to the
// smaller doc id.
TEST(index_ranking_and_ties) {
    SkillIndex ix;
    ix.add(0, "format numbers");
    ix.add(1, "csv report with table and numbers");
    ix.add(2, "table format");
    ix.add(3, "unrelated");
    CHECK_EQ(ix.search("csv table numbers", 10), (std::vector<std::size_t>{1, 0, 2}));
    CHECK_EQ(ix.search("format table", 1), (std::vector<std::size_t>{2}));
    REQUIRE(ix.postings("numbers") != nullptr);
    CHECK_EQ(*ix.postings("numbers"), (std::vector<std::size_t>{0, 1}));
}

//Tests and prints that the implemented search top k function is
//  more time efficient than the std::sort
TEST(index_search_time_comparison) {
    //Message explaining the length of search
    std::cout << "\nSearch time test. To create a fair comparison, the average of 100 tests per search type are analyzed." << std::endl;
    std::cout << "Due to the length of the linear search this takes some time. Be patient." << std::endl;

    SkillIndex ix;
    std::vector<std::string> randDocVec;   //Vector to hold randDocStrings for linear search
    std::string randDocString;  //String to create and emplace a kinda random string for each document
    
    for (int i = 0; i < 100; i++){  //To test for 100 documents
        //Each document will have 10 random numebrs as strings
        randDocString = std::to_string(std::rand());    //Resets the start of the string
        for (int j = 0; j < 9; j++){   //For the other numbers
            randDocString += " ";       //Space to separate words within document
            randDocString += std::to_string(std::rand());   //Random num
        }
        ix.add(i,randDocString);    //Add the ten words to document i
        randDocVec.push_back(randDocString);
    }

    std::chrono::duration<double> avgSearchTimeK;   //Preinitializes the timing variable for calculating average
    std::chrono::duration<double> avgSearchTimeL;
    std::chrono::steady_clock clock;

    for (int i = 0; i < 100; i++){  //To get the average search time, for fairness, 100 search times are analyzed
        std::string searchMe = std::to_string(std::rand());
        for (int j = 0; j < 9; j++){ //Another 10 random words to search for
            searchMe += " ";
            searchMe += std::to_string(std::rand()); 
        }
        auto searchStartK = clock.now();
        ix.search(searchMe,10);
        avgSearchTimeK += clock.now() - searchStartK;

        auto searchStartL = clock.now();
        linear_search(randDocVec,searchMe,10);
        avgSearchTimeL += clock.now() - searchStartL;
    }
    //Calculate averages
    avgSearchTimeK /= 100;
    avgSearchTimeL /= 100;
    CHECK(avgSearchTimeK < avgSearchTimeL);
    std::cout << "For 100 Documents:" << std::endl;
    std::cout << "Average Linear Search Time: " << avgSearchTimeL.count() << std::endl;
    std::cout << "Average Custom TopK Search Time: " << avgSearchTimeK.count() << std::endl;

    for (int i = 100; i < 1000; i++){  //To test for a total of 1000 documents
        //Each document will have 10 random numebrs as strings
        randDocString = std::to_string(std::rand());    //Resets the start of the string
        for (int j = 0; j < 9; j++){   //For the other numbers
            randDocString += " ";       //Space to separate words within document
            randDocString += std::to_string(std::rand());   //Random num
        }
        ix.add(i,randDocString);    //Add the ten words to document i
        randDocVec.push_back(randDocString);
    }

    //Resets the time vector
    avgSearchTimeK = avgSearchTimeK.zero();
    avgSearchTimeL = avgSearchTimeL.zero();

    for (int i = 0; i < 100; i++){  //To get the average search time, for fairness, 100 search times are analyzed
        std::string searchMe = std::to_string(std::rand());
        for (int j = 0; j < 9; j++){ //Another 10 random words to search for
            searchMe += " ";
            searchMe += std::to_string(std::rand()); 
        }
        auto searchStartK = clock.now();
        ix.search(searchMe,10);
        avgSearchTimeK += clock.now() - searchStartK;

        auto searchStartL = clock.now();
        linear_search(randDocVec,searchMe,10);
        avgSearchTimeL += clock.now() - searchStartL;
    }

    avgSearchTimeK /= 100;
    avgSearchTimeL /= 100;
    CHECK(avgSearchTimeK < avgSearchTimeL);
    std::cout << "For 1000 Documents:" << std::endl;
    std::cout << "Linear Search Time: " << avgSearchTimeL.count() << std::endl;
    std::cout << "Average Custom TopK Search Time: " << avgSearchTimeK.count() << std::endl;

    for (int i = 1000; i < 5000; i++){  //To test for a total of 5000 documents
        //Each document will have 10 random numebrs as strings
        randDocString = std::to_string(std::rand());    //Resets the start of the string
        for (int j = 0; j < 9; j++){   //For the other numbers
            randDocString += " ";       //Space to separate words within document
            randDocString += std::to_string(std::rand());   //Random num
        }
        ix.add(i,randDocString);    //Add the ten words to document i
        randDocVec.push_back(randDocString);
    }

    //Resets the time vector
    avgSearchTimeK = avgSearchTimeK.zero();
    avgSearchTimeL = avgSearchTimeL.zero();

    for (int i = 0; i < 100; i++){  //To get the average search time, for fairness, 100 search times are analyzed
        std::string searchMe = std::to_string(std::rand());
        for (int j = 0; j < 9; j++){ //Another 10 random words to search for
            searchMe += " ";
            searchMe += std::to_string(std::rand()); 
        }
        auto searchStartK = clock.now();
        ix.search(searchMe,10);
        avgSearchTimeK += clock.now() - searchStartK;

        auto searchStartL = clock.now();
        linear_search(randDocVec,searchMe,10);
        avgSearchTimeL += clock.now() - searchStartL;
    }

    //Calculate and print averages
    avgSearchTimeK /= 100;
    avgSearchTimeL /= 100;
    CHECK(avgSearchTimeK < avgSearchTimeL);
    std::cout << "For 5000 Documents:" << std::endl;
    std::cout << "Average Linear Search Time: " << avgSearchTimeL.count() << std::endl;
    std::cout << "Average Custom TopK Search Time: " << avgSearchTimeK.count() << std::endl;
    std::cout << std::endl;
}

// =========================================================================
// Your tests (at least 12 more). Spec §8 lists what they must cover.
// =========================================================================

int main(int argc, char** argv) { return mt::run_all(argc, argv); }
