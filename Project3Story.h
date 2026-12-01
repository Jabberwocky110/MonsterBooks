#ifndef TRIFFIDSTORY_H
#define TRIFFIDSTORY_H

#include "Project3.h"
#include <stack>
#include <queue>
#include <string>

using namespace std;

enum WordType 
{ 
   ARTICLE, 
   DETERMINER,
   PREPOSITION, 
   CONJUNCTION, 
   PRONOUN, 
   AUXILIARY, 
   ADJECTIVE, 
   ADVERB, 
   VERB, 
   NOUN 
};


struct FollowNode
{
    string word;
    int count;
    int lastPage;
    int userCount;
    int lastPick;
    FollowNode* followers;
    FollowNode* next;
};

struct WordNode
{
    string word;
    int count;
    WordType type;
    FollowNode* followers;
    FollowNode* related;
    WordNode* next;
};

struct CastNode
{
   Triffid* entry;
   CastNode* next;
};

class TriffidStory
{
   private:
          Triffid MonsterTracker;
          stack<int> PreviousPages;
          stack<int> CurrentNextPages;
          struct SentenceNode
          {
             string text;
             SentenceNode* next;
          };
          SentenceNode* SentenceHead;
          int PickClock;
          int Counter;
          int PageNumber;
          queue<string> WordCategories;
          WordNode* Categories[10];
          int WordTransitions[10][10][10];
          int WordTransitions4[10][10][10][10];
          Triffid* Cast;
          int CastSize;
          int CastCapacity; 
          int StartTries;
          string Topic;
          int TrainPage; 
          bool TrainingUser; 
          WordNode StartNode;
   public:
          TriffidStory();
          ~TriffidStory();
          void Setup();
          void PageNavigation(bool direction);
          void TriggerMonster(const string& response);
          string CleanPage(const string& PageText);
          void ReplaceInvalidCharacters(string& PageText, const string& Invalid, const string& Valid);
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
          bool CapitalCheck(const string& Word);
          bool CheckForNonLetters(const string& word);
          string CleanWord(const string& word);
          bool ResolveWords(const string& word, WordType prev, WordType& type, const string& previousWord);
          bool IsBaseVerb(const string& word);
          bool IsArticle(const string& word);
          bool IsDeterminer(const string& word);
          bool IsPreposition(const string& word);
          bool IsConjunction(const string& word);
          bool IsPronoun(const string& word);
          bool IsAuxiliary(const string& word);
          bool IsAdjective(const string& word);
          bool IsAdverb(const string& word);
          bool IsVerb(const string& word, bool afterAuxiliary);
          WordNode* InsertWord(WordType type, const string& word);
          FollowNode* AddToList(FollowNode*& head, const string& word);
          FollowNode* FindFollower(FollowNode* head, const string& word);
          string PickFromList(FollowNode* head, const string& sentence);
          void FreeFollowers(FollowNode* head);
          WordNode* FindWord(const string& word);
          void CategorizeWords(const string& PageText);
          void AddCast(const string& name);
          void SortCast();
          void PrintCast();
          string FirstWord(const string& sentence);
          bool InvalidStart(const string& word);
          int WeightedPick(const int weights[], int size, int total);
          WordType NextCategory(WordType current, WordType previous, WordType older);
          string PickWord(WordType type, WordNode* previous);
          string GenerateSentence();
          void GenerateOptions(string options[]);
          void PrintOptions(const string options[]);
};

#endif