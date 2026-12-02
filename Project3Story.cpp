/*
File Name: Project3Story.cpp
Programmer: Ivy Slusser
Course: CSC1720 Section 1
Date: November 29, 2026
Path: /home/students/islusser/CSC1720/Project3Story.cpp
Description: This is still being worked on and doesn't have all functionality yet. This class contains information relavent to the text generator and story about the monsters
Help received: AI helped me learn more about text generators and helped with troubleshooting and the implementation, but I designed the overall structure
Compile: g++ Project3Story.cpp Project3.cpp test.cpp -o test.out
Execute: ./test.out
*/

#include "Project3Story.h"
//Included for input and output
#include <iostream>
//Included for stacks
#include <stack>
//Included for file input and output
#include <fstream>
//Included for exceptions
#include <stdexcept>
//Included for file reading
#include <sstream>

//Constructor
MonsterStory::MonsterStory()
{
   //Linked list heads set to null
   SentenceHead = nullptr;
   StartNode.followers = nullptr;
   StartNode.related = nullptr;
   //Counters start at zero
   Counter = 0;
   TrainPage = 0;
   PickClock = 0;
   //Text generator is not training
   TrainingUser = false;
   //Iterates through arrays and sets values to default and zero
   for (int i = 0; i < 10; i++)
   {
      Categories[i] = nullptr;
   }
   for (int a = 0; a < 10; a++)
   {
     for (int b = 0; b < 10; b++)
     {
        for (int c = 0; c < 10; c++)
        {
           WordTransitions[a][b][c] = 0;
        }
     }
   }
   for (int a = 0; a < 10; a++)
   {
      for (int b = 0; b < 10; b++)
      {
         for (int c = 0; c < 10; c++)
         {
            for (int d = 0; d < 10; d++)
            {
               WordTransitions4[a][b][c][d] = 0;
            }
         }
      }
   }
   //Creates a dynamic array for the cast
   Cast = new Monster[1];
   //Starting values for the cast
   CastSize = 0; 
   CastCapacity = 1;
   //Recursion tracker set to zero
   StartTries = 0;
}

//Destructor
MonsterStory::~MonsterStory()
{
   //Deallocates memory for the sentence linked list
   while (SentenceHead != nullptr)
   {
      SentenceNode* next = SentenceHead->next;
      delete SentenceHead;
      SentenceHead = next;
   }
   //Detallocates memory for the array of linked lists
   for (int i = 0; i < 10; i++)
   {
      while (Categories[i] != nullptr)
      {
         //Frees memory in both lists
         FreeFollowers(Categories[i]->followers);
         FreeFollowers(Categories[i]->related);
         FreeFollowers(Categories[i]->subjects);
         FreeFollowers(Categories[i]->objects);
         //Frees memory in words linked list
         WordNode* next = Categories[i]->next;
         delete Categories[i];
         Categories[i] = next;
      }
   }
   //Frees the starting node of the followers linked list
   FreeFollowers(StartNode.followers);
   //Deletes the dynamic cast array
   delete[] Cast;
}

/*
Purpose: To setup the class and respond to the user's input
Param: N/A
Return: Void/Nothing
*/
void MonsterStory::Setup()
{
   //Object of the monster class
   Monster menu;
   //Processes the file
   ifstream ProgressIn("ProgressFile.txt");
   //Loads the first line from the file
   string text = menu.LoadProgressFile(ProgressIn);
   //Tracks how many times the file has been read
   int progressReads = 0;
   //Tracks the last line uploaded from the file
   string lastProgress = "";
   //Training on user data or uploading from the file
   TrainingUser = true;
   //Allows for up to 500 file reads
   while (text != "" && progressReads < 500)
   {
     //Increases counter of user data
     PickClock++;
     //Categorizes the line into grammatical types
     CategorizeWords(text);
     //Stores the last text
     lastProgress = text;
     //Loads another line from the file
     text = menu.LoadProgressFile(ProgressIn);
     //Increases the file read counter
     progressReads++;
   }
   //No longer training on user data
   TrainingUser = false;
   //Setups page turns
   ReadStoryFile();
   //Iterates through the page numbers
   for (int i = 3; i < 278; i++)
   {
     //Trains on the page
     PageNumber = i;
     TrainPage = i;
     //Categorizes words from the page
     CategorizeWords(CleanPage(GetPageText()));
   }
   //Sorts the cast into alphabetical order
   SortCast();
   TurnPage();
   //Continues until the user decides to exit the program
   bool running = true;
   do
   {
      //Generates the sentence
      string response = GenerateSentence();
      //Prints the generated sentence
      cout << response << endl;
      //Stores the user's options
      string options[4];
      //Generates four options for the user
      GenerateOptions(options);
      //Checks if the response included a monster
      TriggerMonster(response);
      //Prints rest of the options menu
      menu.PrintOptionsMenu();
      //Validates the user's input
      char input = menu.ValidateInput();
      //Case statement of user's input
      switch (input)
      {
         case 'A':
         case 'B':
         case 'C':
         case 'D':
         {
            //First four statements converts the option to the correct letter
            string option = options[input - 'A'];
            //Sets the option to another variable
            Topic = option;
            //Ensures the size is greater than 1
            if (CurrentNextPages.size() > 1)
               //Naviagtes to the next page
               PageNavigation(true);
            try
            {
               //Writes the user's choice to their file
               menu.WriteToMonsterFile(option);
               //Increases the counter of how many choices the user has made
               PickClock++;
               //Now training on user data
               TrainingUser = true;
               //Categorizes the option the user picked
               CategorizeWords(option);
               //No longer training based on the user's choices
               TrainingUser = false;
            }
            catch (exception& e)
            {
               //Catches errors relating to the file
               cout << e.what() << endl;
            }
            break;     
         }
         //Ends the game
         case 'E':
                  running = false;
                  break;
         //Prints the game cast in alphabetical order
         case 'F':
                 PrintCast();
                 break;
         //Navigates to the next page
         case 'N':
                 PageNavigation(true);
                 break;
         //Navigates to the previous page
         case 'P':
                 PageNavigation(false);
                 break;
         //Clears the user's progress file
         case 'R':
                 menu.ClearProgress();
                 break;
      }
   }
   while(running);
}

/*
Purpose: To get the text for the next page
Param: N/A
Return: Void/Nothing
*/
void MonsterStory::TurnPage()
{
   //Sets the page number to the top of the stack
   PageNumber = CurrentNextPages.top();
   //Stores the text for a specific page
   FocusText = " ";
   string pageText = CleanPage(GetPageText());
   //The words on the page
   string PageWord;
   //Iterates through the page
   for (int i = 0; i <= pageText.size(); i++)
   {
      //Cleans the page
      if (i == pageText.size() || pageText[i] == ' ' || pageText[i] == '\n')
      {
         string cleaned = CleanWord(PageWord);
         //Only adds words greater than 3 letters
         if (cleaned.size() > 3)
            FocusText += cleaned + " ";
         PageWord = "";
      }
      else
         //Adds the word from the page
         PageWord += pageText[i];
   }
}

/*
Purpose: To trigger a monster encounter if the response contains a monster's name
Param: The response
Return: Void/Nothing
*/
void MonsterStory::TriggerMonster(const string& response)
{
   //Creates a variable based on the enum
   MonsterType found;
   //Searches the page for the monster's name
   if (!SearchPage(ConvertToLowercase(response), found))
   {
      return;
   }
   else
   {
      //Adds a monster if the monster was found
      MonsterTracker.AddMonster(found);
      //Prints the name of the monster found and that the user battled it
      string names[5] = {"Lilliputian", "Brobdingnagian", "Laputan", "Yahoo", "Houyhnhnm"};
      cout << "You battled the " << names[found] << ". It is gone." << endl;
   }
}

string MonsterStory::CleanPage(const string& PageText)
{
   string ImprovedText;
   for (int i = 0; i < PageText.size(); i++)
   {
      unsigned char check = PageText[i];
      if (check  >= 32 || check == '\n')
      {
         ImprovedText += PageText[i];
      }
   }
   ReplaceInvalidCharacters(ImprovedText, "\xE2\x80\x99", "'");
   ReplaceInvalidCharacters(ImprovedText, "\xE2\x80\x98", "'");
   ReplaceInvalidCharacters(ImprovedText, "\xE2\x80\x9C", "\"");
   ReplaceInvalidCharacters(ImprovedText, "\xE2\x80\x9D", "\"");
   ReplaceInvalidCharacters(ImprovedText, "\xE2\x80\x94", "--");
   return ImprovedText;
}

void MonsterStory::ReplaceInvalidCharacters(string& PageText, const string& Invalid, const string& Valid)
{
   size_t place = PageText.find(Invalid);
   while (place != string::npos)
   {
      PageText.replace(place, Invalid.size(), Valid);
      place = PageText.find(Invalid, place + Valid.size());
   }
}

string MonsterStory::GetPageText()
{
   try
   {
    string page; 
    ifstream bookFile("Gulliver'sTravelsBook.txt");
    if (!bookFile)
    {
      throw runtime_error("Could not open book file.");
    }
    else
    {
       for (int i = 1; i <= PageNumber; i++)
       {
        if (!getline(bookFile, page, '\f'))
        {
         throw out_of_range("Page does not exist.");
        }
       }
       return page;
      }
   }
   catch(exception &e)
   {
      cout << e.what() << endl;
      return "";
   }
   return "";
}

void MonsterStory::PageNavigation(bool direction)
{
   if (direction)
   {
      if (!CurrentNextPages.empty())
      {
         PreviousPages.push(CurrentNextPages.top());
         CurrentNextPages.pop();
      }
   }
   else
   {
      if (!PreviousPages.empty())
      {
         CurrentNextPages.push(PreviousPages.top());
         PreviousPages.pop();
      }
   }
   PageNumber = CurrentNextPages.top();
   TurnPage();
}

bool MonsterStory::isAbbreviation(const string& currentText)
{
   if (currentText.empty() || currentText[currentText.size() - 1] != '.')
   {
      return false;
   }
   else
   {
      for (size_t i = currentText.size() - 1; i > 0; i--)
      {
         if (currentText[i - 1] == ' ')
         {
           size_t letters = currentText.size() - 1 - i;
           if (letters <= 3 && letters >= 1 && currentText[i] >= 'A' && currentText[i] <= 'Z')
           {
             return true;
           }
           else
           {
             return false;
           } 
         }
      }
   }
   return false; 
}

void MonsterStory::AppendSentence(SentenceNode*& head, SentenceNode*& tail, const string& text)
{
    SentenceNode* node = new SentenceNode;
    node->text = text;
    node->next = nullptr;
    if (head == nullptr)
    {
        head = node;
        tail = node;
    }
    else
    {
        tail->next = node;
        tail = node;
    }
}

void MonsterStory::CreateSentences(const string& pageText)
{
    SentenceNode* tail = nullptr;
    for (size_t i = 0; i < pageText.size();)
    {
      if (i != 0 && i + 1 >= pageText.size())
      {
         break;
      }
      string current;
      for (size_t j = (i == 0) ? 0 : i + 1; j < pageText.size(); j++)
      {
        i = j + 1;
        char PageCharacter = pageText[j];
        if (PageCharacter == '\n')
        {
           PageCharacter = ' ';
        }
        current += PageCharacter;
        if ((PageCharacter == '.' || PageCharacter == '?' || PageCharacter == '!') && !isAbbreviation(current))
        {
            break;
        }
        i = j + 1;
      }
      if (!current.empty())
      {
         AppendSentence(SentenceHead, tail, current);
      }
   }
}

void MonsterStory::ReadStoryFile()
{
   for (int i = 283; i > 2; i--)
   {
      CurrentNextPages.push(i);
   }
   if (!CurrentNextPages.empty())
   {
      PageNumber = CurrentNextPages.top();
   }
   else
   {
      PageNumber = 3;
   }
}

bool MonsterStory::SearchPage(const string& PageText, MonsterType& Number)
{
   string words[10] = {"Lilliput", "Brobdingnag", "Laput", "Yahoo", "Houyhnhnm", 
                       "lilliput", "brobdingnag", "laput", "yahoo", "houyhnhnm"};
   for (int i = 0; i < 10; i++)
   {
      string word = words[i];
      for (size_t j = 0; j + word.size() <= PageText.size(); j++)
      {
         bool match = true;
         for (size_t k = 0; k < word.size(); k++)
         {
           if (PageText[j + k] == word[k])
           {
              continue;
           }
           else
           {
              match = false;
              break;
           }
         }
         if (match)
         {
            Number = MonsterAppears(i);
            return true;
         }
      }
   }
   return false;
}

MonsterType MonsterStory::MonsterAppears(int Number)
{
   switch (Number)
   {
     case 0: return LILLIPUTIAN;
     case 1: return BROBDINGNAGIAN;
     case 2: return LAPUTAN;
     case 3: return YAHOO;
     case 4: return HOUYHNHNM;
   }
   return LILLIPUTIAN;
}

int MonsterStory::RandomPlace(int size)
{
    if (size <= 0)
    { 
      return 0;
    }
    Counter++;
    long long number = static_cast<long long>(PageNumber) * 37 + static_cast<long long>(Counter) * 17;
    number = (number % 1000003LL);
    number = (number * number + static_cast<long long>(Counter) * 31) % 1000003LL;
    if (number < 0)
    {
        number += 1000003LL;
    }
    return static_cast<int>(number % size);
}

string MonsterStory::ConvertToLowercase(const string& Word)
{
   string Text = Word;
   for (int i = 0; i < Text.size(); i++)
   {
      if (Text[i] >= 'A' && Text[i] <= 'Z')
      {
         Text[i] = Text[i] + 32;
      }
   }
   return Text;
}

string MonsterStory::ConvertToUppercase(const string& Word)
{
   string Text = Word;
   if (Text[0] >= 'a' && Text[0] <= 'z')
   {
      Text[0] = Text[0] - 32;
   }
   return Text;
}

bool MonsterStory::CapitalCheck(const string& Word)
{
   string Text = Word;
   if (Text[0] >= 'A' && Text[0] <= 'Z')
   {
      return true;
   }
   return false;
}

bool MonsterStory::CheckForNonLetters(const string& word)
{
   for (int i = 0; i < word.size(); i++)
   {
      bool upper = word[i] >= 'A' && word[i] <= 'Z';
      bool lower = word[i] >= 'a' && word[i] <= 'z';
      if (!upper && !lower)
      {
         return false;
      }
   }
   return !word.empty();
}

string MonsterStory::CleanWord(const string& word)
{
   string lower = ConvertToLowercase(word);
   string result;
   for (int i = 0; i < lower.size(); i++)
   {
      if ((lower[i] >= 'a' && lower[i] <= 'z') || lower[i] == '\'')
      {
         result += lower[i];
      }
   }
   return result;
}

bool MonsterStory::ResolveWords(const string& word, WordType prev, WordType& type, const string& previousWord)
{
   if (previousWord == "to" && IsBaseVerb(word))
   {
      type = VERB;
      return true;
   }
   if (word == "work")
   {
      if (prev == PRONOUN)
      {
         type = VERB;
         return true;
      }
      if ((prev == ARTICLE || prev == ADJECTIVE))
      {
         type = NOUN;
         return true;
      }
      if (prev == PREPOSITION)
      {
         type = NOUN;
         return true;
      }
   }
   if (word == "very")
   {
      if (prev == ARTICLE || prev == DETERMINER || prev == PRONOUN)
      {
         type = ADJECTIVE;
         return true;
      }
      type = ADVERB;
      return true;
   }
   if (word == "that")
   {
      if (prev == PREPOSITION)
      {
         type = PRONOUN;
         return true;
      }
      if (prev == NOUN || prev == ADJECTIVE)
      {
        type = CONJUNCTION;
        return true;
      }
      type = DETERMINER;
      return true;
   }
   if (word == "much")
   {
      if (prev == ARTICLE || prev == ADJECTIVE)
         type = ADJECTIVE;
      else
         type = ADVERB;

      return true;
   }
   if (word == "first" || word == "last")
   {
      if (prev == ARTICLE || prev == ADJECTIVE)
         type = ADJECTIVE;
      else
         type = ADVERB;

      return true;
   }
   if (word == "one")
   {
      if (prev == ARTICLE || prev == DETERMINER || prev == ADJECTIVE)
      {
         type = PRONOUN;
         return true;
      }
      type = ADJECTIVE;
      return true;
   }
   if (word == "another")
   {
      if (prev == CONJUNCTION || prev == ADVERB)
      {
         type = PRONOUN;
         return true;
      }
      type = DETERMINER;
      return true;
   }
   if (word == "up" || word == "off")
   {
      if (prev == VERB || prev == PRONOUN || prev == NOUN)
      {
         type = ADVERB;
         return true;
      }
      type = PREPOSITION;
      return true;
   }
   return false;
}

bool MonsterStory::IsBaseVerb(const string& word)
{
   string verbs[] = {
      "be", "do", "have", "go", "come", "make",
      "take", "give", "get", "know", "think",
      "see", "find", "tell", "say", "want",
      "need", "work", "write", "read", "speak",
      "believe", "understand", "return", "appear",
      "seem", "become", "remain", "leave",
      "stand", "look", "feel", "hear", "run"
   };
   int size = sizeof(verbs) / sizeof(verbs[0]);
   for (int i = 0; i < size; i++)
   {
      if (word == verbs[i])
         return true;
   }
   return false;
}

bool MonsterStory::IsArticle(const string& word)
{
    string articles[3] = {"the", "a", "an"};
    for (int i = 0; i < 3; i++)
    {
      if (word == articles[i])
      {
         return true;
      }
    }
    return false;
}

bool MonsterStory::IsDeterminer(const string& word)
{
   string determiners[17] = {"every", "each", "this", "these", "those", "some", "any",
                             "no", "all", "both", "such", "another", "either", "neither",
                             "our", "your", "enough"};
   for (int i = 0; i < 17; i++)
   {
      if (word == determiners[i])
         return true;
   }
   return false;
}

bool MonsterStory::IsPreposition(const string& word)
{
   string prepositions[23] = {"in", "on", "at", "to", "of", "with", "from", "by", "for",
                              "into", "upon", "among", "about", "between", "against",
                              "under", "over", "through", "without", "within", "like",
                              "up", "off"};
   for (int i = 0; i < 23; i++)
   {
      if (word == prepositions[i])
      {
         return true;
      }
   }
   return false;
}

bool MonsterStory::IsConjunction(const string& word)
{
   string conjunctions[23] = {"and", "but", "or", "nor", "yet", "so",
                              "although", "though", "because", "while",
                              "if", "that", "which", "whom", "whose", "than", 
                              "whether", "where", "who", "until", "whereas", "wherein",
                              "whereby"};
   for (int i = 0; i < 23; i++)
   {
      if (word == conjunctions[i])
      {
         return true;
      }
   }
   return false;
}

bool MonsterStory::IsPronoun(const string& word)
{
   string pronouns[13] = {"i", "he", "she", "it", "they", "we", "you", "my", "his", "her", "their", "me", "him"};
   for (int i = 0; i < 13; i++)
   {
      if (word == pronouns[i])
      {
         return true;
      }
   }
   return false;
}

bool MonsterStory::IsAuxiliary(const string& word)
{
   string auxiliaries[23] = {"is", "was", "were", "are", "be", "been", "had", "has", 
                             "have", "would", "should", "could", "will", "shall",
                             "does", "may", "did", "am", "being", "can", "might", 
                             "must", "ought"};
   for (int i = 0; i < 23; i++)
   {
      if (word == auxiliaries[i])
      {
         return true;
      }
   }
   return false;
}

bool MonsterStory::IsAdjective(const string& word)
{
   string adjectives[36] = {"good", "great", "small", "large", "true", "able",
                            "little", "own", "whole", "other", "same", "several",
                            "young", "old", "new", "first", "last", "many",
                            "kindred", "sacred", "cold", "old", "austrian", "bad", "violent", 
                            "extraordinary", "ancient", "some", "much", "convenient", 
                            "several", "eastern", "high", "other", "excellent",
                            "repulsive"};
   for (int i = 0; i < 36; i++)
   {
      if (word == adjectives[i])
      {
         return true;
      }
   }
   int n = word.size();
   if (n >= 5)
   {
      string end3 = word.substr(n - 3);
      string end2 = word.substr(n - 2);
      if (end3 == "ous" || end3 == "ful" || end3 == "ble" ||
          end3 == "ive" || end3 == "ish")
      {
         return true;
      }
   }
   return false;
}

bool MonsterStory::IsAdverb(const string& word)
{
   string adverbs[27] = {"not", "very", "now", "then", "there", "here", "also",
                         "likewise", "only", "often", "never", "before", "too",
                         "still", "again", "ever", "together", "more", "less",
                        "therefore", "well", "almost", "quite", "perhaps",
                         "however", "indeed", "next"};
   for (int i = 0; i < 27; i++)
   {
      if (word == adverbs[i])
      {
         return true;
      }
   }
   int n = word.size();
   if (n >= 4 && word[n - 2] == 'l' && word[n - 1] == 'y')
   {
      return true;
   }
   return false;
}

bool MonsterStory::IsVerb(const string& word, bool afterAuxiliary)
{
   string irregular[58] = {"drew", "found", "took", "came", "went", "saw", "made",
                        "said", "told", "knew", "gave", "got", "left", "kept",
                        "held", "felt", "thought", "brought", "began", "became",
                        "spoke", "wrote", "ran", "stood", "heard", "met", "sent",
                        "led", "fell", "grew", "do", "hold", "order", "remember", "strike",
                         "know", "done", "pretend", "dispute", "believe", "understand",
                         "convey", "agree", "speak", "draws", "finds", "takes", "comes",
                         "goes", "sees", "take", "writen", "add", "preserve", "deserve",
                        "excuse", "produce", "paid"};
   for (int i = 0; i < 58; i++)
   {
      if (word == irregular[i])
      {
        return true;
      }
   }
   if (afterAuxiliary && IsBaseVerb(word))
   {
      return true;
   }
   int size = word.size();
   if (size >= 4 && (word[size - 2] == 'e' && word[size - 1] == 'd' || word[size - 3] == 'i' && word[size - 2] == 'n' && word[size -1] == 'g'))
   {
      if (word == "hundred" || word == "morning" || word == "evening" || word == "king" || word == "thing" || word == "seaweed")
      {
         return false;
      }
      return true;
   }
   else
   {
      return false;
   }
}

void MonsterStory::CategorizeWords(const string& PageText)
{
   CreateSentences(PageText);
   for (SentenceNode* p = SentenceHead; p != nullptr; p = p->next)
   {
      string word;
      for (int i = 0; i <= p->text.size(); i++)
      {
         if (i == p->text.size() || p->text[i] == ' ')
         {
            if (word != "")
            {
               WordCategories.push(word);
            }
            word = "";
         }
         else
         {
            word += p->text[i];
         }
      }
      WordType threeBack = ARTICLE;
      WordType twoBack = ARTICLE;
      WordType previousType = ARTICLE;
      int wordsSeen = 0;
      WordNode* previousNode = &StartNode;
      WordNode* lastNoun = nullptr;
      WordNode* lastVerb = nullptr; 
      int sinceVerb = 99; 
      FollowNode* pairEntry = nullptr;
      WordNode* contentNodes[40];
      int contentCount = 0;
      string previousWord;
      while (!WordCategories.empty())
      {
         string original = WordCategories.front();
         WordCategories.pop();
         string lowercase = CleanWord(original);
         if (lowercase == "")
         {
            continue;
         }
         bool AfterAuxiliary = (previousType == AUXILIARY);
         WordType type;
         if (ResolveWords(lowercase, previousType, type, previousWord)) {}
         else if (IsArticle(lowercase))            type = ARTICLE;
         else if (IsDeterminer(lowercase))     type = DETERMINER;
         else if (IsPreposition(lowercase))   type = PREPOSITION;
         else if (IsConjunction(lowercase))     type = CONJUNCTION;
         else if (IsPronoun(lowercase))     type = PRONOUN;
         else if (IsAuxiliary(lowercase))     type = AUXILIARY;
         else if (IsAdjective(lowercase))   type = ADJECTIVE;
         else if (IsAdverb(lowercase))   type = ADVERB;
         else if (IsVerb(lowercase, AfterAuxiliary)) type = VERB;
         else                               type = NOUN;
         WordNode* CurrentNode = InsertWord(type, lowercase);
         if (type == VERB)
         {
            if (lastNoun != nullptr)
            {
               AddToList(CurrentNode->subjects, lastNoun->word);
               lastVerb = CurrentNode;
               sinceVerb = 0;
            }
         }
         else if (type == NOUN)
         {
            if (lastVerb != nullptr && sinceVerb <= 5)
            {
               AddToList(lastVerb->objects, lowercase);           
               lastNoun = CurrentNode;
               sinceVerb++;
            }
         }
         else
         {
            sinceVerb++;
         }
         if ((type == NOUN || type == VERB || type == ADJECTIVE) &&
         lowercase.size() >= 4 && contentCount < 40)
         {
            contentNodes[contentCount] = CurrentNode;
            contentCount++;
         }
         if (previousNode != nullptr)
         {
           if (pairEntry != nullptr && !TrainingUser)
           {
              AddToList(pairEntry->followers, lowercase);
           }
           pairEntry = AddToList(previousNode->followers, lowercase);
         }
         previousNode = CurrentNode;
        if (type == NOUN && wordsSeen > 0 && original.size() > 2 &&
        CapitalCheck(original) && CheckForNonLetters(original))
        {
           AddCast(original);
        }
         if (wordsSeen >= 2)
         {
           WordTransitions[twoBack][previousType][type]++;
         }
         if (wordsSeen >= 3)
         {
            WordTransitions4[threeBack][twoBack][previousType][type]++;
         }
         threeBack = twoBack;
         twoBack = previousType;
         previousType = type;
         wordsSeen++;
         previousWord = lowercase;
      }
      if (previousNode != &StartNode)
      {
         if (pairEntry != nullptr)
         {
            AddToList(pairEntry->followers, ".");
         }
         AddToList(previousNode->followers, ".");
      }
      for (int a = 0; a < contentCount; a++)
      {
         for (int b = a + 1; b < contentCount && b <= a + 4; b++)
         {
            AddToList(contentNodes[a]->related, contentNodes[b]->word);
            AddToList(contentNodes[b]->related, contentNodes[a]->word);
         }
      }
   }
   while (SentenceHead != nullptr)
   {
      SentenceNode* next = SentenceHead->next;
      delete SentenceHead;
      SentenceHead = next;
   }
}

WordNode* MonsterStory::InsertWord(WordType type, const string& word)
{
   WordNode* tail = nullptr;
   for (WordNode* p = Categories[type]; p != nullptr; p = p->next)
   {
      if (p->word == word)
      {
         p->count++;
         return p;
      }
      tail = p;
   }
   WordNode* node = new WordNode;
   node->word = word;
   node->count = 1;
   node->type = type;
   node->followers = nullptr;
   node->related = nullptr; 
   node->next = nullptr;
   node->subjects = nullptr;
   node->objects = nullptr;
   if (tail == nullptr)
   {
      Categories[type] = node;
   }
   else
   {
      tail->next = node; 
   }
   return node;
}

FollowNode* MonsterStory::AddToList(FollowNode*& head, const string& word)
{
   FollowNode* tail = nullptr;
   for (FollowNode* f = head; f != nullptr; f = f->next)
   {
      if (f->word == word)
      {
         f->count++;
         if (TrainingUser)
         {
            f->userCount++;
            f->lastPick = PickClock;
         }
         else
         {
            f->lastPage = TrainPage;
         }
         return f;
      }
      tail = f;
   }
   FollowNode* created = new FollowNode;
   created->word = word;
   created->count = 1;
   created->userCount = 0;
   created->lastPick = 0;
   created->lastPage = TrainPage;
   if (TrainingUser)
   {
      created->userCount = 1;
      created->lastPick = PickClock;
      created->lastPage = -100;
   }                
   created->userCount = TrainingUser ? 1 : 0;      
   created->followers = nullptr;
   created->next = nullptr;
   if (tail == nullptr)
      head = created;
   else
      tail->next = created;
   return created;
}

FollowNode* MonsterStory::FindFollower(FollowNode* head, const string& word)
{
   for (FollowNode* f = head; f != nullptr; f = f->next)
      if (f->word == word)
         return f;
   return nullptr;
}

string MonsterStory::PickFromList(FollowNode* head, const string& sentence, int prepRun,  WordNode* subject, WordNode* verb)
{
   string chosen = "";
   int total = 0;
   for (FollowNode* f = head; f != nullptr; f = f->next)
   {
      int weight = f->count * 10;
      if (f->userCount > 0 && head != StartNode.followers)
      {
         int age = PickClock - f->lastPick;
         weight += f->userCount * 3;
         weight += 60 / (1 + age);
      }
      if (f->word.size() > 3 && FocusText.find(" " + f->word + " ") != string::npos)
         weight += 40;                               
      if (f->word.size() > 3 && Topic.find(f->word) != string::npos)
         weight += 15;                       
      if (f->word == "." && sentence.size() < 25)
         weight = 0;
      if (prepRun >= 1)
      {
         WordNode* n = FindWord(f->word);
         if (n != nullptr && n->type == PREPOSITION)
         {
            if (prepRun == 1)
               weight = weight / 3;    
            else
               weight = 0;              
         }
      }
      WordNode* n = FindWord(f->word);
      if (n != nullptr)
      {
         if (n->type == VERB && subject != nullptr &&
            FindFollower(n->subjects, subject->word) != nullptr)
            weight += 60;
         if (n->type == NOUN && verb != nullptr)
         {
            if (FindFollower(verb->objects, f->word) != nullptr)
               weight += 60;
            else if (verb->objects != nullptr)
               weight = weight / 3;       
         }
      }                         
      if (weight > 0)
      {
         total += weight;
         if (RandomPlace(total) < weight)
            chosen = f->word;
      }
   }
   return chosen;
}

void MonsterStory::FreeFollowers(FollowNode* head)
{
   while (head != nullptr)
   {
      FollowNode* next = head->next;
      FreeFollowers(head->followers);
      delete head;
      head = next;
   }
}

WordNode* MonsterStory::FindWord(const string& word)
{
   for (int t = 0; t < 10; t++)
      for (WordNode* p = Categories[t]; p != nullptr; p = p->next)
         if (p->word == word)
            return p;
   return nullptr;
}

void MonsterStory::AddCast(const string& name)
{
   for (int i = 0; i < CastSize; i++)
   {
      if (Cast[i].GetName() == name)
      {
         return;
      }
   }
   if (CastSize == CastCapacity)
   {
      Monster* bigger = new Monster[CastCapacity * 2];
      for (int i = 0; i < CastSize; i++)
      {
         bigger[i] = Cast[i];
      }
      delete[] Cast;
      Cast = bigger;
      CastCapacity = CastCapacity * 2;
   }
   Cast[CastSize] = Monster(name);
   CastSize++;
}

void MonsterStory::SortCast()
{
   for (int i = 0; i < CastSize - 1; i++)
   {
      for (int j = 0; j < CastSize - 1 - i; j++)
      {
         if (Cast[j + 1] ^ Cast[j])
         {
            Monster temp = Cast[j];
            Cast[j] = Cast[j + 1];
            Cast[j + 1] = temp;
         }
      }
   }
}

void MonsterStory::PrintCast()
{
   for (int i = 0; i < CastSize; i++)
   {
     if (Cast[i].GetName() != "Bull" && Cast[i].GetName() != "Austrian" && Cast[i].GetName() != "Year")
     {
        cout << Cast[i].GetName() << endl;
     }
   }
}

string MonsterStory::FirstWord(const string& sentence)
{
   string first;
   for (int i = 0; i < sentence.size() && sentence[i] != ' '; i++)
   {
      first += sentence[i];
   }
   return ConvertToLowercase(first);
}

bool MonsterStory::InvalidStart(const string& word)
{
   string banned[28] = {"me", "him", "her", "them", "us", "its", "than", 
                       "that", "which", "while", "when", "as", "after", "because",
                       "although", "though", "if", "whether", "who", "whose", "whom",
                       "wherein", "against", "of", "about", "kind", "what", "how"};
   for (int i = 0; i < 28; i++)
   {
      if (word == banned[i])
      {
         return true;
      }
   }
   return false;
}

int MonsterStory::WeightedPick(const int weights[], int size, int total)
{
   int r = RandomPlace(total);
   for (int i = 0; i < size; i++)
   {
      r = r - weights[i];
      if (r < 0)
      {
         return i;
      }
   }
   return size - 1;
}

WordType MonsterStory::NextCategory(WordType current,
                                    WordType previous,
                                    WordType older)
{
   int weights[10] = {0};
   int total = 0;
   for (int i = 0; i < 10; i++)
   {
      weights[i] = WordTransitions4[older][previous][current][i];
      total += weights[i];
   }
   if (total == 0)
   {
      for (int i = 0; i < 10; i++)
      {
         weights[i] = WordTransitions[previous][current][i];
         total += weights[i];
      }
   }
   if (total == 0)
   {
      for (int a = 0; a < 10; a++)
      {
         for (int i = 0; i < 10; i++)
         {
            weights[i] += WordTransitions[a][current][i];
         }
      }
      for (int i = 0; i < 10; i++)
      {
         total += weights[i];
      }
   }
   if (total == 0)
   {
      return NOUN;
   }
   return static_cast<WordType>(
      WeightedPick(weights, 10, total));
}

string MonsterStory::PickWord(WordType type, WordNode* previous)
{
   int total = 0;
   for (WordNode* p = Categories[type]; p != nullptr; p = p->next)
   {
      int weight = p->count;
      if (previous != nullptr)
      {
         for (FollowNode* f = previous->followers; f != nullptr; f = f->next)
         {
            if (f->word == p->word)
            {
               weight += f->count * 10;
               break;
            }
         }
      }
      total += weight;
   }
   if (total == 0)
   {
      return "";
   }
   int r = RandomPlace(total);
   for (WordNode* p = Categories[type]; p != nullptr; p = p->next)
   {
      int weight = p->count;
      if (previous != nullptr)
      {
         for (FollowNode* f = previous->followers; f != nullptr; f = f->next)
         {
            if (f->word == p->word)
            {
               weight += f->count * 10;
               break;
            }
         }
      }
      if (p->word.size() > 3 && Topic.find(p->word) != string::npos)
      {
         weight += p->count * 3 + 4;
      }
      for (FollowNode* rel = p->related; rel != nullptr; rel = rel->next)
      {
         if (rel->word.size() > 3 && Topic.find(rel->word) != string::npos)
         {
            weight += rel->count * 2;
         }
      }
      r = r - weight;
      if (r < 0)
      {
         return p->word;
      }
   }
   return "";
}

string MonsterStory::GenerateSentence()
{
   string sentence;
   WordType lastType = ARTICLE;
   WordType twoBack = ARTICLE;
   bool hasVerb = false;
   int prepRun = 0;  
   bool hasMainClauseVerb = false;
   int wordCount = 0;
   int verbCount = 0;
   bool sawSubordinator = false;
   WordNode* current = &StartNode;    
   FollowNode* pairEntry = nullptr; 
   string prevWord = "";  
   WordNode* subject = nullptr; 
   WordNode* verb = nullptr;
   for (int i = 0; i < 24; i++)
   {
      string word = "";
      if (pairEntry != nullptr && pairEntry->followers != nullptr)
      {
         word = PickFromList(pairEntry->followers, sentence, prepRun, subject, verb);
      }
      if (word == "")
      {
         word = PickFromList(current->followers, sentence, prepRun, subject, verb);
      }
      if (word == "" || word == ".")
      {
         break;                          
      }
      pairEntry = FindFollower(current->followers, word);
      current = FindWord(word);
      if (current == nullptr)
      {
         break;
      }
      string lowerWord = ConvertToLowercase(word);
      WordType actualType = current->type;
      ResolveWords(lowerWord, lastType, actualType, prevWord);
      prevWord = lowerWord;
      if (i == 0 && current->type != NOUN &&
      current->type != ARTICLE && current->type != PRONOUN)
      {
         if (StartTries < 100)
         {
            StartTries++;
            return GenerateSentence();
         }
      }
      if (actualType == PREPOSITION)
         prepRun++;
      else if (actualType == VERB || actualType == AUXILIARY)
         prepRun = 0;
      twoBack = lastType;
      lastType = actualType;
      if (actualType == VERB || actualType == AUXILIARY)
      {
         hasVerb = true;
         verbCount++;
         if (!sawSubordinator)
         {
            hasMainClauseVerb = true;
         }
      }
      if (i == 0 || word == "i")
      {
         word = ConvertToUppercase(word);
      }
      for (int k = 0; k < CastSize; k++)
      {
         if (ConvertToLowercase(Cast[k].GetName()) == lowerWord &&
            lowerWord.size() >= 5 && current->type == NOUN)
         {
            word = Cast[k].GetName();
            break;
         }
      }
      if (lowerWord == "that" || lowerWord == "which" || lowerWord == "who" ||
          lowerWord == "whom" || lowerWord == "whose" || lowerWord == "when" ||
          lowerWord == "where" || lowerWord == "because" || lowerWord == "although" ||
          lowerWord == "though" || lowerWord == "if" || lowerWord == "whether")
      {
         sawSubordinator = true;
      }
      if (i >= 6 && (lowerWord == "and" || lowerWord == "or" || lowerWord == "but"))
      {
         if (sentence.size() > 0 && sentence[sentence.size() - 1] == ' ')
         {
            string withoutSpace = sentence.substr(0, sentence.size() - 1);
            if (withoutSpace.size() > 0 && withoutSpace[withoutSpace.size() - 1] != ',')
            {
               sentence = withoutSpace + ", ";
            }
         }
      }
      sentence += word;
      sentence += " ";
      wordCount++;
   }
   if (sentence.size() > 0 && sentence[sentence.size() - 1] == ' ')
   {
      sentence = sentence.substr(0, sentence.size() - 1);
   }
   size_t andPos = sentence.rfind(" and ");
   if (andPos != string::npos && andPos > 10)
   {
      string afterAnd = sentence.substr(andPos + 5);
      if (afterAnd.find("ing ") != string::npos || afterAnd.find("my ") == 0)
      {
         sentence = sentence.substr(0, andPos);
      }
   }
   bool trimming = true;
   while (trimming && !sentence.empty())
   {
      size_t lastSpace = sentence.rfind(' ');
      string lastWord;
      if (lastSpace == string::npos)
      {
         lastWord = sentence;
      }
      else
      {
         lastWord = sentence.substr(lastSpace + 1);
      }
      if (lastWord.size() > 0 && lastWord[lastWord.size() - 1] == ',')
      {
         lastWord = lastWord.substr(0, lastWord.size() - 1);
      }
      string lowerLast = ConvertToLowercase(lastWord);
      WordNode* lastNode = FindWord(CleanWord(lastWord));
      bool isTrailing = (lastNode != nullptr && 
                            (lastNode->type == VERB || lastNode->type == AUXILIARY
                            || lastNode->type == ARTICLE));
      if (isTrailing || lowerLast == "and" || lowerLast == "or" || lowerLast == "but" ||
          lowerLast == "nor" || lowerLast == "yet" || lowerLast == "so" ||
          lowerLast == "of" || lowerLast == "to" || lowerLast == "with" ||
          lowerLast == "in" || lowerLast == "at" || lowerLast == "on" ||
          lowerLast == "for" || lowerLast == "from" || lowerLast == "by" ||
          lowerLast == "into" || lowerLast == "upon" || lowerLast == "among" ||
          lowerLast == "about" || lowerLast == "between" || lowerLast == "against" ||
          lowerLast == "under" || lowerLast == "over" || lowerLast == "through" ||
          lowerLast == "without" || lowerLast == "within" || lowerLast == "like" ||
          lowerLast == "near" || lowerLast == "as" || lowerLast == "after" ||
          lowerLast == "before" || lowerLast == "until" || lowerLast == "while" ||
          lowerLast == "when" || lowerLast == "because" || lowerLast == "although" ||
          lowerLast == "though" || lowerLast == "if" || lowerLast == "whether" ||
          lowerLast == "than" || lowerLast == "the" || lowerLast == "a" ||
          lowerLast == "an" || lowerLast == "my" || lowerLast == "his" ||
          lowerLast == "her" || lowerLast == "its" || lowerLast == "their" ||
          lowerLast == "who" || lowerLast == "whom" || lowerLast == "which" ||
          lowerLast == "that" || lowerLast == "where" || lowerLast == "whose" ||
          lowerLast == "much" || lowerLast == "i" || lowerLast == "he" 
          || lowerLast == "she" || lowerLast == "each" || lowerLast == "they" 
          || lowerLast == "some" || lowerLast == "rather" || lowerLast == "whoever")
      {
         if (lastSpace == string::npos)
         {
            sentence = "";
            trimming = false;
         }
         else
         {
            sentence = sentence.substr(0, lastSpace);
         }
      }
      else
      {
         trimming = false;
      }
   }
   if (sentence.size() > 0 && sentence[sentence.size() - 1] == ',')
   {
      sentence = sentence.substr(0, sentence.size() - 1);
   }
   if (sentence.size() > 0 && sentence[sentence.size() - 1] != '.')
   {
      sentence = sentence + ".";
   }
   bool stillHasVerb = false;
   int remainingWords = 0;
   string scanWord;
   for (size_t idx = 0; idx <= sentence.size(); idx++)
   {
      if (idx == sentence.size() || sentence[idx] == ' ' || sentence[idx] == '.')
      {
         if (!scanWord.empty())
         {
            remainingWords++;
            string cleaned = CleanWord(scanWord);
            WordNode* n = FindWord(cleaned);
            if (n != nullptr && (n->type == VERB || n->type == AUXILIARY))
            {
               stillHasVerb = true;
            }
            scanWord = "";
         }
      }
      else
      {
         scanWord += sentence[idx];
      }
   }
   string first = FirstWord(sentence);
   if ((!stillHasVerb || !hasMainClauseVerb || remainingWords < 4) && StartTries < 100)
   {
      StartTries++;
      return GenerateSentence();
   }
   else if (remainingWords >= 14 && verbCount < 2 && StartTries < 100)
   {
      StartTries++;
      return GenerateSentence();
   }
   else if (sentence != "" && (InvalidStart(first) || first == "id") && StartTries < 100)
   {
      StartTries++;
      return GenerateSentence();
   }
   else
   {
      StartTries = 0;
      return sentence;
   }
}

void MonsterStory::GenerateOptions(string options[])
{
   for (int i = 0; i < 4; i++)
   {
      string candidate = GenerateSentence();
      int tries = 0;
      for (int j = 0; j < i && tries < 5; j++)
      {
         if (candidate.substr(0, 25) == options[j].substr(0, 25))
         {
            candidate = GenerateSentence();
            tries++;
            j = -1;
         }
      }
      options[i] = candidate;
   }
   PrintOptions(options);
}

void MonsterStory::PrintOptions(const string options[])
{
   char letter = 'A';
   for (int i = 0; i < 4; i++)
   {
      cout << letter << ") " << options[i] << endl;
      letter++;
   }
}