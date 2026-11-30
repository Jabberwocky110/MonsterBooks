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
   PREPOSITION, 
   CONJUNCTION, 
   PRONOUN, 
   AUXILIARY, 
   ADJECTIVE, 
   ADVERB, 
   VERB, 
   NOUN 
};

enum VerbForm
{
    BASE_FORM,
    THIRD_PERSON,
    PAST_TENSE,
    PRESENT_PARTICIPLE,
    PAST_PARTICIPLE
};

enum VerbRole
{
    MAIN_VERB,
    AUXILIARY_VERB,
    LINKING_VERB,
    INFINITIVE_VERB,
    PARTICIPLE
};

struct VerbCompatibility
{
    string word;
    VerbForm form;

    string compatiblePronouns[10];
    int pronounCount = 0;

    string compatibleAuxiliaries[15];
    int auxiliaryCount = 0;
};

struct VerbContext
{
    bool hasSubject;
    bool needsMainVerb;
    bool needsBaseVerb;
    bool needsParticiple;
    bool needsComplement;
};

struct FollowNode
{
    string word;
    int count;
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

bool ResolveWords(
    const string& word,
    const string& previousWord,
    const string& nextWord,
    WordType previousType,
    bool first,
    WordType& type
);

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
          int Counter;
          int PageNumber;
          queue<string> WordCategories;
          WordNode* Categories[9];
          int WordTransitions[9][9][9];
          int WordTransitions4[9][9][9][9];
          Triffid* Cast;
          int CastSize;
          int CastCapacity; 
          int StartTries;
          string Topic;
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
          bool IsPreposition(const string& word);
          bool IsConjunction(const string& word);
          bool IsPronoun(const string& word);
          bool IsAuxiliary(const string& word);
          bool IsAdjective(const string& word);
          bool IsAdverb(const string& word);
          bool IsVerb(const string& word, bool afterAuxiliary);
          VerbForm GetVerbForm(const string& word);
          bool IsVerbCompatible(const VerbCompatibility& verb, const string& previousWord);
          WordNode* InsertWord(WordType type, const string& word);
          FollowNode* AddToList(FollowNode*& head, const string& word);
          FollowNode* FindFollower(FollowNode* head, const string& word);
          string PickFromList(FollowNode* head, WordType type, WordType previousType, const string& sentence);
          void FreeFollowers(FollowNode* head);
          WordNode* FindWord(const string& word, WordType type);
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