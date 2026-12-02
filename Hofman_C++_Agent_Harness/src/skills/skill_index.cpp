// src/skills/skill_index.cpp — YOU IMPLEMENT. Spec §6.3.

#include "skills/skill_index.h"
#include "util/min_heap.h"
#include "util/text.h"

void SkillIndex::add(std::size_t doc_id, std::string_view text) {
    // TODO
    // Clue: use unique_tokens(text), not tokenize(text): a word that appears
    // twice in one document must post its doc_id only once.
    std::vector<std::string> tokens = unique_tokens(text);  //Tokenize the text into all unique tokens
    for (std::string token : tokens){   //For each unique token in the text
        if (postings_.find(token) == postings_.end()){  //If this word has not yet been encountered
            postings_.insert({token, std::vector<std::size_t>{doc_id}});    //Then insert this word as the first in a vector of documents containing the word
        } else {    //Else if this word has been encountered before
            postings_.at(token).push_back(doc_id);  //Ad this document's id to that word's reverse index
        }
    }
    //No return type
}

const std::vector<std::size_t>* SkillIndex::postings(std::string_view word) const {
    // TODO
    // Clue: the map's keys are std::string, so find(word) with a
    // string_view does not compile in C++17: use find(std::string(word)).
    // Return the address of the vector inside the map (&it->second).
        
    if (postings_.find(std::string(word)) == postings_.end()){  //If the desired word does not appear in any documents
        return nullptr; //Must return nullptr at failure. 
    }
    //Else, return the address of that word's list of documents that contain it
    return &(postings_.at(std::string(word)));
}

std::size_t SkillIndex::word_count() const noexcept {
    return postings_.size();    //Returns total number of unique words
}

std::vector<std::size_t> SkillIndex::search(std::string_view query, std::size_t k) const {
    // TODO: score documents using only the posting lists of the query's
    // words, then rank with top_k().
    // Clues:
    //  * Count with  std::unordered_map<std::size_t, std::size_t> score;
    //    walking the posting list of each word of unique_tokens(query)
    //    (a repeated query word counts once).
    //  * Put (score, doc_id) pairs in a vector and call top_k with a
    //    comparator meaning "a is WORSE than b": lower score is worse; with
    //    equal scores the LARGER doc_id is worse.
    //  * Don't copy the lambda in skill_index_linear.cpp: that one is a
    //    std::sort order ("a comes first"), the opposite direction.

    if (k == 0 || query.empty()) return std::vector<std::size_t>{};  //If k is zero or query is empty, return the empty vector early to save time -- will work without this

    std::unordered_map<std::size_t, std::size_t> score; //Hash map to keep track of doc_id scores
    std::vector<std::string> queryTokens = unique_tokens(query);    //Turn the query into unique tokens
    std::vector<std::size_t> docIds;    //Holds the unique docIds for later finding

    for (std::string token : queryTokens){  //For each unique token in the query
        const std::vector<std::size_t>* docList = postings(std::string_view(token));  //Gets a pointer for the list of documents which contain this word
        if (docList == nullptr) continue;   //Continue early if no documents contain this word
        for (std::size_t docId : *docList){ //For each document in the list for this word
            if (score.find(docId) == score.end()){  //If this document not yet seem
                score.insert({docId, 1});   //Insert to scores with a score of 1 for its first appearance
                docIds.push_back(docId);    //Save that this document has a score >= 1 for later use
            } else {    //If the document has been seen before
                score.at(docId)++;  //Increment the score of this document for containing another word in query
            }
        }
    }
    //After everything has received its score
    if (docIds.empty()) return std::vector<std::size_t>{};  //If no word in the query is within any document, return the empty vector early to save time
    std::vector<std::pair<std::size_t, std::size_t>> scoreIds;  //Holds pairs of (score, docId) in a vector to use top_k function
    for (std::size_t id : docIds){  //For each unique docId
        scoreIds.push_back({score.at(id),id});  //Push back itself with its score
    }

    //Custom functor comparator struct used to order the pairs according to spec
    //  Specifically by higher scores before lower, but lower indeces above higher if scores are tied
    struct ComplexLessThan {
        bool operator()(const std::pair<std::size_t, std::size_t>& a, const std::pair<std::size_t, std::size_t>& b) const {
            if (a.first < b.first) {return true;}        //If a has a lower score than b, a is less
            else if (a.first == b.first) {               //If a and b are tied in score,
                if (a.second < b.second) return false;   //      if a has a lower docId than b, a is greater
                else                     return true;    //      else, return a is less than b
            }
            else return false;                           //Else, b is greater than a
        }
    };
    scoreIds = top_k(scoreIds,k,ComplexLessThan());   //Uses top_k function to sort
    
    std::vector<std::size_t> out;   //Output vector
    for (auto id : scoreIds){       //For each pair in the vector
        out.push_back(id.second);   //Take the document id at thiss position
    }

    return out; //Output should be sorted top k, or empty
}
