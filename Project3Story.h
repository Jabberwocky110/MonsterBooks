/*
File Name: Project3Story.h
Programmer: Ivy Slusser
Course: CSC1720 Section 1
Date: November 29, 2026
Path: /home/students/islusser/CSC1720/Project3Story.h
Description: This is still being worked on and doesn't have all functionality yet. This class contains information relavent to the text generator and story about the monsters
Help received: AI helped me learn more about text generators and helped with troubleshooting and the implementation, but I designed the overall structure
Compile: g++ Project3Story.cpp Project3.cpp test.cpp -o test.out
Execute: ./test.out
*/

#ifndef MonsterSTORY_H
#define MonsterSTORY_H

//Composition relationship "Story has a monster"
#include "Project3.h"
//Included for stacks
#include <stack>
//Included for queues
#include <queue>
//Included for strings
#include <string>

using namespace std;

//Enum of 10 different word types in sentences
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

//Linked list that tracks the words appearing before the words in the story
struct FollowNode
{
    //Word in the story
    string word;
    //Count of how many times it appeared
    int count;
    //Last page in the story
    int lastPage;
    //Count of how many times the user's word appeared
    int userCount;
    //Last word pick
    int lastPick;
    //Pointer to the following word
    FollowNode* followers;
    //Pointer to the next word
    FollowNode* next;
};

//Linked list that tracks the words in the story and their grammatical type
struct WordNode
{
    //The word in the story
    string word;
    //The count of how many times that word appears
    int count;
    //The grammatical type of the word
    WordType type;
    //The following node
    FollowNode* followers;
    //Pointer to a related type
    FollowNode* related;
    //Pointer to the next word
    WordNode* next;
};

//Struct for the cast of the story, which also includes locations
struct CastNode
{
   //Entry in the cast
   Monster* entry;
   //Next entry
   CastNode* next;
};

class MonsterStory
{
   private:
          //Tracks monster appearing in the story
          Monster MonsterTracker;
          //The previous pages to the user's current page
          stack<int> PreviousPages;
          //The next pages to the user's current page
          stack<int> CurrentNextPages;
          //Linked list that tracks the sentence
          struct SentenceNode
          {
             //The text in the sentence
             string text;
             //Pointer to the next sentence
             SentenceNode* next;
          };
          //Head of the sentence linked list
          SentenceNode* SentenceHead;
          //Tracks how many options the user picked and updates probability weights
          int PickClock;
          //Counts how many times the deterministic function was called
          int Counter;
          //The page number the user is on
          int PageNumber;
          //Stores words in a sentence
          queue<string> WordCategories;
          //Array of word types
          WordNode* Categories[10];
          //Track transitions between words
          int WordTransitions[10][10][10];
          int WordTransitions4[10][10][10][10];
          //The Proper nouns appearing in the book
          Monster* Cast;
          //The size of the cast in the book
          int CastSize;
          //The capacity of the cast in the book
          int CastCapacity; 
          //Tracker for recursion in generate sentence
          int StartTries;
          //The option the user picked
          string Topic;
          //The current page the user is on is given priority
          int TrainPage; 
          //Checks whether the text generator is training on the user's information
          bool TrainingUser; 
          //The starting node of the linked list of words
          WordNode StartNode;
   public:
          //Constructor for the class
          MonsterStory();
          //Destructor for the class
          ~MonsterStory();
          //Setups the class
          void Setup();
          //Navigates the pages in the book
          void PageNavigation(bool direction);
          //Triggers a monster encounter
          void TriggerMonster(const string& response);
          //Cleans the page, which was converted to txt from a pdf
          string CleanPage(const string& PageText);
          //Replaces invalid character on the page
          void ReplaceInvalidCharacters(string& PageText, const string& Invalid, const string& Valid);
          //Fills the stacks with the number of valid pages in the book
          void ReadStoryFile();
          //Gets text for the page the user is on
          string GetPageText();
          //Divides the page into sentences
          void CreateSentences(const string& PageText);
          //Checks if text is an abbreviation
          bool isAbbreviation(const string& currentText);
          //Appends a sentence to the sentence linked list
          void AppendSentence(SentenceNode*& head, SentenceNode*& tail, const string& text);
          //Searhces a page for monsters to trigg encounters
          bool SearchPage(const string& PageText, MonsterType& Number);
          //Returns the monster type that appears on the page
          MonsterType MonsterAppears(int Number);
          //Mathematical deterministic function 
          int RandomPlace(int size);
          //Converts text to lowercase
          string ConvertToLowercase(const string& Word);
          //Converts text to uppercase
          string ConvertToUppercase(const string& Word);
          //Checks for capital letters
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
          string PickFromList(FollowNode* head, const string& sentence, int prepRun);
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