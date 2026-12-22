#pragma once
#include <vector>
#include <string>

struct Trie
{

	struct Node
	{
		~Node();

		static constexpr int MaxChildren = 128;
		Node* children[MaxChildren] = {nullptr}; //ascii
		bool isEndOfWord = false;

		bool ContainsChild(char aChar) const;
		void AddChild(char aChar, Node* aChild);
		Node* GetChild(char aChar);
		void SetEndOfWord();
		bool IsEndOfWord() const;
	};


	Trie();
	~Trie(); 

	Node* root;

	void Insert(const char* aWord) const;
	bool Search(const char* aWord) const;
	bool StartsWith(const char* aPrefix) const;
	Node* GetPrefixNode(const char* aPrefix) const;
	Node* GetRoot() const;


	bool HasSuggestion(const std::string& aQuery, std::string& outResult);

};

struct FuzzyMatch {
	std::string word;
	int distance;
};

struct MatchComparator {
	bool operator()(const FuzzyMatch& a, const FuzzyMatch& b) const 
	{
		if (a.distance != b.distance)
		{
			return a.distance < b.distance;
		}
		return a.word < b.word;
	}
};

void SearchRecursive(Trie::Node* node, const std::string& word, const std::string& query, std::vector<int>& prevRow, int maxDist, std::vector<FuzzyMatch>& results);

std::string Autocomplete(Trie& aTrie, const std::string& aQuery, int aMaxDist);