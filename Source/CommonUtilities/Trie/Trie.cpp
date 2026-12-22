#include "CommonUtilities.pch.h"
#include "Trie.h"
#include <sstream>

#define MAX_WORD_LEN 128

Trie::Trie()
{
	root = new Node();
}

Trie::~Trie()
{
	delete root;
	root = nullptr;
}

void Trie::Insert(const char* aWord) const
{
	Node* node = root;
	size_t length = strnlen_s(aWord, MAX_WORD_LEN);
	for (size_t i = 0; i < length; i++)
	{
		if (!node->ContainsChild(aWord[i]))
		{
			node->AddChild(aWord[i], new Node());
		}
		node = node->GetChild(aWord[i]);
	}
	node->SetEndOfWord();
}

bool Trie::Search(const char* aWord) const
{
	Node* node = root;
	size_t length = strnlen_s(aWord, MAX_WORD_LEN);
	for (int i = 0; i < length; i++) {
		if (!node->ContainsChild(aWord[i]))
		{
			return false;
		}
		node = node->GetChild(aWord[i]);
	}
	return node->IsEndOfWord();
}

bool Trie::StartsWith(const char* aPrefix) const {
	Node* node = root;
	size_t length = strnlen_s(aPrefix, MAX_WORD_LEN);
	for (int i = 0; i < length; i++) {
		if (!node->ContainsChild(aPrefix[i]))
		{
			return false;
		}
		node = node->GetChild(aPrefix[i]);
	}
	return true;
}

Trie::Node* Trie::GetPrefixNode(const char* aPrefix) const
{
	Node* node = root;
	size_t length = strnlen_s(aPrefix, MAX_WORD_LEN);
	for (int i = 0; i < length; i++) 
	{
		if (!node->ContainsChild(aPrefix[i]))
		{
			return nullptr;
		}
		node = node->GetChild(aPrefix[i]);
	}
	return node;
}

Trie::Node* Trie::GetRoot() const
{
	return root;
}

bool Trie::HasSuggestion(const std::string& aQuery, std::string& outResult)
{
	struct Trie::Node* node = root;
	std::stringstream ss;
	for (char c : aQuery) {
		if (!node->ContainsChild(c))
		{
			return false;
		}
		ss << c;
		node = node->GetChild(c);
	}

	while (!node->IsEndOfWord())
	{
		for (char c = 0; c < Trie::Node::MaxChildren; c++)
		{
			if (node->ContainsChild(c))
			{
				ss << c;
				node = node->GetChild(c);
				break;
			}
		}
	}

	
	
	outResult = ss.view();


	return true;
}

Trie::Node::~Node()
{
	for (size_t i = 0; i < Node::MaxChildren; i++)
	{
		delete children[i];
		children[i] = nullptr;
	}
}

bool Trie::Node::ContainsChild(char aChar) const
{
	return children[aChar] != nullptr;
}

void Trie::Node::AddChild(char aChar, Node* aChild)
{
	children[aChar] = aChild;
}

Trie::Node* Trie::Node::GetChild(char aChar)
{
	return children[aChar];
}

void Trie::Node::SetEndOfWord()
{
	isEndOfWord = true;
}

bool Trie::Node::IsEndOfWord() const
{
	return isEndOfWord;
}



void SearchRecursive(Trie::Node* node, const std::string& word, const std::string& query, std::vector<int>& prevRow, int maxDist, std::vector<FuzzyMatch>& results)
{

	if (node == nullptr) return;

	int m = static_cast<int>(query.size());
	std::vector<int> currRow(m + 1);
	currRow[0] = prevRow[0] + 1;

	for (int i = 1; i <= m; ++i) 
	{
		int insertCost = currRow[i - 1] + 1;
		int deleteCost = prevRow[i] + 1;
		int replaceCost = prevRow[i - 1] + (word.back() == query[i - 1] ? 0 : 1);
#undef max
		currRow[i] = std::max({ insertCost, deleteCost, replaceCost });
	}

	if (node->IsEndOfWord() && currRow[m] <= maxDist) 
	{
		results.push_back({ word, currRow[m] });
	}

	if (*min_element(currRow.begin(), currRow.end()) > maxDist) 
	{
		return;
	}

	for (char c = 0; c < Trie::Node::MaxChildren; ++c)
	{
		if (node->GetChild(c) != nullptr)
		{
			char nextChar = c;
			SearchRecursive(node->GetChild(c), word + nextChar, query, currRow, maxDist, results);
		}
	}
}

std::string Autocomplete(Trie& aTrie, const std::string& query, int maxDist)
{

	std::vector<FuzzyMatch> all_matches;
	Trie::Node* root = aTrie.GetRoot();

	for (char i = 0; i < Trie::Node::MaxChildren; i++)
	{
		std::vector<int> prevRow(query.size() + 1);
		for (int j = 0; j < prevRow.size(); ++j)
		{
			prevRow[j] = j;
		}

		std::string word_prefix;
		char nextChar = static_cast<char>(i);
		if (root->GetChild(nextChar))
		{
			SearchRecursive(root->GetChild(nextChar), word_prefix + nextChar, query, prevRow, maxDist, all_matches);
		}
	}

	sort(all_matches.begin(), all_matches.end(), MatchComparator{});


	if (all_matches.empty())
	{
		return "NOTHING";
	}
	return all_matches[0].word;
}