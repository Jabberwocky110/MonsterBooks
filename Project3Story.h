#ifndef TRIFFIDSTORY_H
#define TRIFFIDSTORY_H

#include "Project3.h"
#include <stack>
#include <queue>
#include <string>

using namespace std;

enum WordType { ARTICLE, PREPOSITION, VERB, NOUN, ADVERB};
int WordTransitions[5][5]; 

struct WordNode
{
    string word;
    int count;
    WordNode* next;
};

class TriffidStory
{
   private:
          stack<int> PreviousPages;
          stack<int> CurrentNextPages;
          struct SentenceNode
          {
             string text;
             SentenceNode* next;
          };
          SentenceNode* SentenceHead;
          int Counter;
          int PageNumber;
          queue<string> WordCategories;
          WordNode* Categories[4];
   public:
          TriffidStory();
          ~TriffidStory();
          void Setup();
          void PageNavigation(bool direction);
          string CleanPage(const string& PageText);
          void ReplaceInvalidCharacters(string& PageText, const string& Invalid, const string& Valid);
          string ReadPage();
          void ReadStoryFile();
          string GetPageText();
          void CreateSentences(const string& PageText);
          bool isAbbreviation(const string& currentText);
          void AppendSentence(SentenceNode*& head, SentenceNode*& tail, const string& text);
          bool SearchPage(const string& PageText, MonsterType& Number);
          MonsterType MonsterAppears(int Number); 
          int RandomPlace(int size);
          string ConvertToLowercase(const string& Word);
          string ConvertToUppercase(const string& Word);
          string CleanWord(const string& word);
          bool IsArticle(const string& word);
          bool IsPreposition(const string& word);
          void InsertWord(WordType type, const string& word);
          void CategorizeWords(const string& PageText);
};

#endif