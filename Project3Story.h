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
    int firstPage;    
    int pageHits[10];
    //Count of how many times the user's word appeared
    int userCount;
    //Last word pick
    int lastPick;
    //Pointer to the following word
    FollowNode* followers;
    //Pointer to the next word
    FollowNode* next;
};

struct LearnedDefinition
{
   string word;
   string partOfSpeech;
   string definitionText;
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
    //Subjects of a sentence tracked
    FollowNode* subjects;
    //Objeects of a sentence tracked
    FollowNode* objects;
    // before[t] = times a word of category t came right before this word
    int before[10];   
    int after[10];
    int afterToCount = 0;
    int sectionCount[10] = {0}; // counts per tenth of the book (pages ~3..283)
    int firstPage = 0;
    int lastPage = 0;
};

//Linked list for the cast of the story, which also includes locations
struct CastNode
{
   //Entry in the cast
   Monster* entry;
   //Next entry
   CastNode* next;
};

//Tracks subjects and objects for the page
struct FactNode
{
   string subject;
   string verb;
   string object;
   int page;
   FactNode* next;
};

struct LexNode 
{ 
   string word; WordType type; LexNode* next; 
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
          //Aids in remembering a sentence's topic
          string FocusText;
          //Gives each user options its own direction
          int Bias;
          //How active a word is
          FollowNode* Activation;
          //Facts throughout a page
          FactNode* Facts; 
          LexNode* Lexicon;
          int articleByLetter[3][26]; 
          int LessonsRight;
          int LessonsTotal;
   public:
          //Constructor for the class
          MonsterStory();
          //Destructor for the class
          ~MonsterStory();
          //Setups the class
          void Setup();
          //Gets text for the next page
          void TurnPage();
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
          //Ensures every character is a letter and removes characters such as punctuation
          bool CheckForNonLetters(const string& word);
          //This function clears a word's attached punctuation
          string CleanWord(const string& word);
          //This function resolves words that have multiple grammatical classifications depending on the context
          bool ResolveWords(const string& word, WordType prev, WordType& type, const string& previousWord);
          //This function checks for base verbs such as go and run
          bool IsBaseVerb(const string& word);
          //Checks if a word is an article
          bool IsArticle(const string& word);
          //Checks if a word is a determiner
          bool IsDeterminer(const string& word);
          //Checks if a word is a preposition
          bool IsPreposition(const string& word);
          //Checks if a word is a conjunction
          bool IsConjunction(const string& word);
          //Checks if a word is a pronoun
          bool IsPronoun(const string& word);
          //Checks if a word is an auxiliary
          bool IsAuxiliary(const string& word);
          //Checks if a word is an adjective
          bool IsAdjective(const string& word);
          //Checks if a word is an adverb
          bool IsAdverb(const string& word);
          //Checks if a word is a verb
          bool IsVerb(const string& word, bool afterAuxiliary);
          //Inserts a word into the data structure
          WordNode* InsertWord(WordType type, const string& word);
          //Inserts a word into the followers linked list, using information such as nearby words and whether it is training on the user's information as context
          FollowNode* AddToList(FollowNode*& head, const string& word);
          //Finds the next word in the linked list
          FollowNode* FindFollower(FollowNode* head, const string& word);
          //Uses probability weights to pick the next word
          string PickFromList(FollowNode* head, const string& sentence, int prepRun,  WordNode* subject, WordNode* verb);
          //Destructs linked lists
          void FreeFollowers(FollowNode* head);
          //Finds a word in the data structure
          WordNode* FindWord(const string& word);
          //Categorizes words into grammatcial categories
          void CategorizeWords(const string& PageText);
          //Adds proper nouns to the cast lists
          void AddCast(const string& name);
          //Uses bubble sort to sort the cast in alphabetical order
          void SortCast();
          //Prints the cast
          void PrintCast();
          //Finds the first word in a sentence and converts it to uppercase
          string FirstWord(const string& sentence);
          //Checks if a word is an invalid starting word
          bool InvalidStart(const string& word);
          //Aids in deterministically picking the next word
          int WeightedPick(const int weights[], int size, int total);
          //Predicts the next grammatical category and adjusts the probability weights accordingly
          WordType NextCategory(WordType current, WordType previous, WordType older);
          //Picks the actual word
          string PickWord(WordType type, WordNode* previous);
          //Generates a sentence and combines the words
          string GenerateSentence();
          //Generates 4 options and runs generate sentence 4 times
          void GenerateOptions(string options[]);
          //Prints the user options
          void PrintOptions(const string options[]);  
          //Boosts the liklihood of a word's appearance
          void Boost(const string& word, int amount);
          void Activate(WordNode* node, int amount);
          void ActivateText(const string& text, int amount);
          void Decay();
          int ActivationOf(const string& word);
          FactNode* ChooseFact();
          int GetBookSection(int page) const;
          void RecordLinkPage(FollowNode* node, int page) const;
          void WriteFollowerListToFile(ofstream& out, const char* label, const FollowNode* head, int limit) const;
          void WriteLearnedDefinitions(const string& filename, const string& target) const;
          void TrainDefinitionFromBook(const string& target);
          const WordNode* FindWord(const string& word) const;
          string WordTypeLabel(WordType t) const;
          void GetTopFollowerWords(const FollowNode* head, string topWords[], int topCounts[], int maxCount) const;
          void BuildProfile(WordType type, double profile[20]);
          double Match(const WordNode* n, const double profile[20]) const;
          int PromoteLearnedWords();
          void AddLexicon(const string& word, WordType type);
          bool LookupLexicon(const string& word, WordType& type);
          void LoadLexicon(const string& filename);
          int ArticleIndex(const string& word);
          void ScoreArticles(const string& prev, const string& next, double score[3]);
          void ArticleLesson();
};

#endif