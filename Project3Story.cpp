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
   Activation = nullptr;
   Facts = nullptr;
   Lexicon = nullptr;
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
   //Bias to user options is none
   Bias = 0;
   for (int i = 0; i < 3; i++)
   {
      for (int j = 0; j < 26; j++)
      {
         articleByLetter[i][j] = 0;
      }
   }
   LessonsRight = 0;
   LessonsTotal = 0;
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
   FreeFollowers(Activation);
   //Deletes the dynamic cast array
   delete[] Cast;
   delete Lexicon;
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
   LoadLexicon("LearnedWords.txt");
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
   int learned = PromoteLearnedWords();
   cout << "Learned " << learned << " new words from context." << endl;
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
               //Weights text higher based on the user's option
               Decay();
               ActivateText(option, 40);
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
         case 'T':
                 ArticleLesson();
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
   if (!CurrentNextPages.empty())
      PageNumber = CurrentNextPages.top();
   else
      PageNumber = PreviousPages.top();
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
   Decay();
   ActivateText(pageText, 6); 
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

/*
Purpose: To clean a page of invalid characters from txt conversion and replace them with apostrophes
Param: The text on the page
Return: The cleaned text
*/
string MonsterStory::CleanPage(const string& PageText)
{
   //String for the improved text
   string ImprovedText;
   //Iterates through the page character by character
   for (int i = 0; i < PageText.size(); i++)
   {
      unsigned char check = PageText[i];
      //Removes invalid characters
      if (check  >= 32 || check == '\n')
      {
         //Adds the text to the string
         ImprovedText += PageText[i];
      }
   }
   //Replaces removed character unicode with the regular characters
   ReplaceInvalidCharacters(ImprovedText, "\xE2\x80\x99", "'");
   ReplaceInvalidCharacters(ImprovedText, "\xE2\x80\x98", "'");
   ReplaceInvalidCharacters(ImprovedText, "\xE2\x80\x9C", "\"");
   ReplaceInvalidCharacters(ImprovedText, "\xE2\x80\x9D", "\"");
   ReplaceInvalidCharacters(ImprovedText, "\xE2\x80\x94", "--");
   return ImprovedText;
}

/*
Purpose: To clean a page of invalid characters
Param: The text on the page, the invalid character, the valid character
Return: Void/Nothing
*/
void MonsterStory::ReplaceInvalidCharacters(string& PageText, const string& Invalid, const string& Valid)
{
   //The invalid character is found
   size_t place = PageText.find(Invalid);
   //Iterates while there is text on the page
   while (place != string::npos)
   {
      //Replaces the invalid character with a valid character
      PageText.replace(place, Invalid.size(), Valid);
      //Puts the valid character back in the invalid character's place
      place = PageText.find(Invalid, place + Valid.size());
   }
}

/*
Purpose: To get the text of a page in the book
Param: N/A
Return: The page text
*/
string MonsterStory::GetPageText()
{
   try
   {
    //The text on the page
    string page; 
    //Opens the file
    ifstream bookFile("Gulliver'sTravelsBook.txt");
    //Throws an error if the file can't be opened
    if (!bookFile)
    {
      throw runtime_error("Could not open book file.");
    }
    else
    {
       //Iterates to the page of the book
       for (int i = 1; i <= PageNumber; i++)
       {
        //Throws an eror if it can't get the page
        if (!getline(bookFile, page, '\f'))
        {
         throw out_of_range("Page does not exist.");
        }
       }
       //Returns the text on the page
       return page;
      }
   }
   catch(exception &e)
   {
      cout << e.what() << endl;
      //Returns nothing if there is problem
      return "";
   }
   return "";
}

/*
Purpose: To control page naviagtion in the book
Param: The direction of the page movement
Return: Void/Nothing
*/
void MonsterStory::PageNavigation(bool direction)
{
   //Moves foward a page
   if (direction)
   {
      //Checks if the stack is empty
      if (!CurrentNextPages.empty())
      {
         //Moves the old page onto the previous pages stack
         PreviousPages.push(CurrentNextPages.top());
         //Removes the old page from the next pages stack
         CurrentNextPages.pop();
      }
   }
   else
   {
      //Checks if the stack is empty
      if (!PreviousPages.empty())
      {
         //Moves the current page onto the next pages stack
         CurrentNextPages.push(PreviousPages.top());
         //Removes the old page from the previous pages stack
         PreviousPages.pop();
      }
   }
   //The page number is the lowest page number on the current pages stack if it isn't the last page
   if (!CurrentNextPages.empty())
   {
      PageNumber = CurrentNextPages.top();
   }
   else
   {
      PageNumber = PreviousPages.top();
   }
   //Gets the next page
   TurnPage();
}

/*
Purpose: To check for empty text and abbreviations
Param: The current text
Return: True if it is an abbrevaition, false if it is not
*/
bool MonsterStory::isAbbreviation(const string& currentText)
{
   //Checks for empty text and checks the next doesn't end with a period
   if (currentText.empty() || currentText[currentText.size() - 1] != '.')
   {
      return false;
   }
   else
   {
      //Iterates back from the period to find the most recent space
      for (size_t i = currentText.size() - 1; i > 0; i--)
      {
         if (currentText[i - 1] == ' ')
         {
           //Calcualtes the number of characters between the word and the period
           size_t letters = currentText.size() - 1 - i;
           //Returns true if the word is at least 3 characters and starts with an uppercase letter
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

/*
Purpose: To append a sentence to the sentence linked list
Param: The head node, the tail, and the text of the sentence
Return: Void/Nothing
*/
void MonsterStory::AppendSentence(SentenceNode*& head, SentenceNode*& tail, const string& text)
{
    //Creates a new node
    SentenceNode* node = new SentenceNode;
    //Adds the text
    node->text = text;
    //Sets the tail to null
    node->next = nullptr;
    //Checks if the list is empty
    if (head == nullptr)
    {
        head = node;
        tail = node;
    }
    else
    {
        //Appends to the end of the list
        tail->next = node;
        tail = node;
    }
}

/*
Purpose: To break a page's text into sentences
Param: The text on the page
Return: Void/Nothing
*/
void MonsterStory::CreateSentences(const string& pageText)
{
    //Tail is null
    SentenceNode* tail = nullptr;
    //Iterates through the page
    for (size_t i = 0; i < pageText.size();)
    {
      // Skip leading spaces or newlines before starting a new sentence
      while (i < pageText.size() && (pageText[i] == ' ' || pageText[i] == '\n'))
      {
         i++;
      }
      //Current text
      string current;
      //Iterates through the characters on the page
      for (size_t j = i; j < pageText.size(); j++)
      {
        i = j + 1;
        //Character on the page
        char PageCharacter = pageText[j];
        //Replaces page breaks with spaces
        if (PageCharacter == '\n')
        {
           PageCharacter = ' ';
        }
        //Adds the character to the current text
        current += PageCharacter;
        //Exits the inner loop for punctuation and abbreviations
        if ((PageCharacter == '.' || PageCharacter == '?'  || PageCharacter == ';'  || PageCharacter == '!') && !isAbbreviation(current))
        {
            break;
        }
      }
      //Ensures the current text isn't empty before appending it to the sentence linked list
      if (!current.empty())
      {
         AppendSentence(SentenceHead, tail, current);
      }
   }
}

/*
Purpose: To initialize the pages in the stack for the book
Param: N/A
Return: Void/Nothing
*/
void MonsterStory::ReadStoryFile()
{
   //Iterates through the number of useful pages in the book and adds the numbers to the current pages stack
   for (int i = 283; i > 2; i--)
   {
      CurrentNextPages.push(i);
   }
   //Gets the first page number
   PageNumber = CurrentNextPages.top();
}

/*
Purpose: To search the repsonse for the monsters' names
Param: The monster's type and the repsonse being searched
Return: True if a monster was found, false if one wasn't found
*/
bool MonsterStory::SearchPage(const string& PageText, MonsterType& Number)
{
   //The monster names being searched for
   string words[10] = {"Lilliput", "Brobdingnag", "Laput", "Yahoo", "Houyhnhnm", 
                       "lilliput", "brobdingnag", "laput", "yahoo", "houyhnhnm"};
   //Iterates through the array
   for (int i = 0; i < 10; i++)
   {
      //Separates the word
      string word = words[i];
      //Iterates through the text
      for (size_t j = 0; j + word.size() <= PageText.size(); j++)
      {
         //Whether a monster was found
         bool match = true;
         //Iterates through the word and checks if each character matches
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
            //Gets the monster's number
            if (i < 5)
            {
               Number = MonsterAppears(i);
            }
            else
            {
               Number = MonsterAppears(i - 5);
            }
            return true;
         }
      }
   }
   return false;
}

/*
Purpose: To match the monster's number to it in the enum
Param: The monster's number
Return: The monster
*/
MonsterType MonsterStory::MonsterAppears(int Number)
{
   //Returns the monster based on its index in the enum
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

/*
Purpose: To deterministically generate a number for the text generator, based on user information
Param: The size of the number being generated
Return: The number
*/
int MonsterStory::RandomPlace(int size)
{
    //Returns 0 if the size is negative or zero
    if (size <= 0)
    { 
      return 0;
    }
    //Increases the counter of how many times it was called
    Counter++;
    //Generates a number with a linear seed combination
    long long number = static_cast<long long>(PageNumber) * 37 + static_cast<long long>(Counter) * 17;
    //Introduces nonlinearity and converts the number to a prime number just over 10^6
    number = (number % 1000003LL);
    number = (number * number + static_cast<long long>(Counter) * 31) % 1000003LL;
    //Normalizes a negative number
    if (number < 0)
    {
        number += 1000003LL;
    }
    //Returns the number
    return static_cast<int>(number % size);
}

/*
Purpose: To convert a word to lowercase
Param: The word
Return: The word lowercase
*/
string MonsterStory::ConvertToLowercase(const string& Word)
{
   string Text = Word;
   //Iterates through the word
   for (int i = 0; i < Text.size(); i++)
   {
      //Converts each character to a lowercase character
      if (Text[i] >= 'A' && Text[i] <= 'Z')
      {
         Text[i] = Text[i] + 32;
      }
   }
   return Text;
}

/*
Purpose: To convert a word to uppercase
Param: The word
Return: The word uppercase
*/
string MonsterStory::ConvertToUppercase(const string& Word)
{
   string Text = Word;
   //Converts the first character to uppercase
   if (Text[0] >= 'a' && Text[0] <= 'z')
   {
      Text[0] = Text[0] - 32;
   }
   return Text;
}

/*
Purpose: To check if a word is capitalized
Param: The word
Return: True if it is capitalized, false if it isn't
*/
bool MonsterStory::CapitalCheck(const string& Word)
{
   string Text = Word;
   //Checks if the first letter is a capital letter
   if (Text[0] >= 'A' && Text[0] <= 'Z')
   {
      return true;
   }
   return false;
}

/*
Purpose: To check for nonletters in a word
Param: The word
Return: True if the word contains only letters, false if it doesn't
*/
bool MonsterStory::CheckForNonLetters(const string& word)
{
   //Iterates through the word
   for (int i = 0; i < word.size(); i++)
   {
      //Uppercase letters
      bool upper = word[i] >= 'A' && word[i] <= 'Z';
      //Lowercase letters
      bool lower = word[i] >= 'a' && word[i] <= 'z';
      //Returns false if the word contains other characters
      if (!upper && !lower)
      {
         return false;
      }
   }
   //Only returns true if the word isn't empty
   return !word.empty();
}

/*
Purpose: To clean a word of nonletters
Param: The word
Return: The cleaned word
*/
string MonsterStory::CleanWord(const string& word)
{
   //Converts the word to lowercase
   string lower = ConvertToLowercase(word);
   string result;
   //Iterates through the word
   for (int i = 0; i < lower.size(); i++)
   {
      //Only adds letters to the result
      if ((lower[i] >= 'a' && lower[i] <= 'z') || lower[i] == '\'')
      {
         result += lower[i];
      }
   }
   return result;
}

/*
Purpose: To resolve words in the text generator with multiple meanings
Param: The word, the previous word, the word's type, the previous word's type
Return: True if a word needed to be resolved, false if it didn't
*/
bool MonsterStory::ResolveWords(const string& word, WordType prev, WordType& type, const string& previousWord)
{
   //Checks for base verbs such as to run
   if (previousWord == "to" && IsBaseVerb(word))
   {
      type = VERB;
      return true;
   }
   //Resolves the multiple categories of the word work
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
   //Resolves the multiple categories of the word very and switches its type based on context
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
   //Checks the context of the word that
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
   //Looks at the context of the word much
   if (word == "much")
   {
      if (prev == ARTICLE || prev == ADJECTIVE)
         type = ADJECTIVE;
      else
         type = ADVERB;

      return true;
   }
   //Looks at first and last
   if (word == "first" || word == "last")
   {
      if (prev == ARTICLE || prev == ADJECTIVE)
         type = ADJECTIVE;
      else
         type = ADVERB;

      return true;
   }
   //Checks the word one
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
   //Checks the word another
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
   //Checks the context of the words up and off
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

/*
Purpose: To check if a word is a base verb
Param: The word
Return: True if a word is a base verb, false if it isn't
*/
bool MonsterStory::IsBaseVerb(const string& word)
{
   //Array of base verbs
   string verbs[] = {
      "be", "do", "have", "go", "come", "make",
      "take", "give", "get", "know", "think",
      "see", "find", "tell", "say", "want",
      "need", "work", "write", "read", "speak",
      "believe", "understand", "return", "appear",
      "seem", "become", "remain", "leave",
      "stand", "look", "feel", "hear", "run"
   };
   //Calculates number of verbs in the array
   int size = sizeof(verbs) / sizeof(verbs[0]);
   for (int i = 0; i < size; i++)
   {
      //Compares the word against the words in the array
      if (word == verbs[i])
         return true;
   }
   return false;
}

/*
Purpose: To check if a word is an article
Param: The word
Return: True if a word is an article, false if it isn't
*/
bool MonsterStory::IsArticle(const string& word)
{
    //Array of articles
    string articles[3] = {"the", "a", "an"};
    //Iterates through the array and checks if the word matches any of the articles
    for (int i = 0; i < 3; i++)
    {
      if (word == articles[i])
      {
         return true;
      }
    }
    return false;
}

/*
Purpose: To check if a word is an determiner
Param: The word
Return: True if a word is an determiner, false if it isn't
*/
bool MonsterStory::IsDeterminer(const string& word)
{
   //Array of determiners
   string determiners[17] = {"every", "each", "this", "these", "those", "some", "any",
                             "no", "all", "both", "such", "another", "either", "neither",
                             "our", "your", "enough"};
   //Iterates through the array and checks if a word is a determiner
   for (int i = 0; i < 17; i++)
   {
      if (word == determiners[i])
         return true;
   }
   return false;
}

/*
Purpose: To check if a word is a preposition
Param: The word
Return: True if a word is an preposition, false if it isn't
*/
bool MonsterStory::IsPreposition(const string& word)
{
   //Array of prepositions
   string prepositions[24] = {"in", "on", "at", "to", "of", "with", "from", "by", "for",
                              "into", "upon", "among", "about", "between", "against",
                              "under", "over", "through", "without", "within", "like",
                              "up", "off", "after"};
   //Iterates through the array and checks if a word is a preposition
   for (int i = 0; i < 24; i++)
   {
      if (word == prepositions[i])
      {
         return true;
      }
   }
   return false;
}

/*
Purpose: To check if a word is a conjunction
Param: The word
Return: True if a word is an conjunction, false if it isn't
*/
bool MonsterStory::IsConjunction(const string& word)
{
   //Array of conjunctions
   string conjunctions[23] = {"and", "but", "or", "nor", "yet", "so",
                              "although", "though", "because", "while",
                              "if", "that", "which", "whom", "whose", "than", 
                              "whether", "where", "who", "until", "whereas", "wherein",
                              "whereby"};
   //Iterates through the array of the conjunctions and checks if the word matches
   for (int i = 0; i < 23; i++)
   {
      if (word == conjunctions[i])
      {
         return true;
      }
   }
   return false;
}

/*
Purpose: To check if a word is a pronoun
Param: The word
Return: True if a word is an pronoun, false if it isn't
*/
bool MonsterStory::IsPronoun(const string& word)
{
   //Array of pronouns
   string pronouns[15] = {"i", "he", "she", "it", "they", "we", "you", "my", 
                          "his", "her", "their", "me", "him", "them", "us"};
   //Iterates through the array of the pronouns and checks if the word matches
   for (int i = 0; i < 15; i++)
   {
      if (word == pronouns[i])
      {
         return true;
      }
   }
   return false;
}

/*
Purpose: To check if a word is an auxiliary
Param: The word
Return: True if a word is an auxiliry, false if it isn't
*/
bool MonsterStory::IsAuxiliary(const string& word)
{
   //Array of auxiliaries
   string auxiliaries[23] = {"is", "was", "were", "are", "be", "been", "had", "has", 
                             "have", "would", "should", "could", "will", "shall",
                             "does", "may", "did", "am", "being", "can", "might", 
                             "must", "ought"};
   //Iterates through the array of the auxiliaries and checks if the word matches an auxiliary
   for (int i = 0; i < 23; i++)
   {
      if (word == auxiliaries[i])
      {
         return true;
      }
   }
   return false;
}

/*
Purpose: To check if a word is an adjective
Param: The word
Return: True if a word is an adjective, false if it isn't
*/
bool MonsterStory::IsAdjective(const string& word)
{
   //Array of adjectives
   string adjectives[36] = {"good", "great", "small", "large", "true", "able",
                            "little", "own", "whole", "other", "same", "several",
                            "young", "old", "new", "first", "last", "many",
                            "kindred", "sacred", "cold", "old", "austrian", "bad", "violent", 
                            "extraordinary", "ancient", "some", "much", "convenient", 
                            "several", "eastern", "high", "other", "excellent",
                            "repulsive"};
   //Iterates through the array of the adjectives and checks if the word matches an adjective
   for (int i = 0; i < 36; i++)
   {
      if (word == adjectives[i])
      {
         return true;
      }
   }
   //If the word is five words or higher, it can be classified by a common ending
   int n = word.size();
   if (n >= 5)
   {
      string end3 = word.substr(n - 3);
      string end2 = word.substr(n - 2);
      if (end3 == "ous" || end3 == "ful" || end3 == "ble" ||
          end3 == "ive" || end3 == "ish")
      {
         if (word == "stable")
         {
            return false;
         }
         return true;
      }
   }
   return false;
}

/*
Purpose: To check if a word is an adverb
Param: The word
Return: True if a word is an adverb, false if it isn't
*/
bool MonsterStory::IsAdverb(const string& word)
{
   //Array of adverbs
   string adverbs[27] = {"not", "very", "now", "then", "there", "here", "also",
                         "likewise", "only", "often", "never", "before", "too",
                         "still", "again", "ever", "together", "more", "less",
                        "therefore", "well", "almost", "quite", "perhaps",
                         "however", "indeed", "next"};
   //Checks if the word is in the array
   for (int i = 0; i < 27; i++)
   {
      if (word == adverbs[i])
      {
         return true;
      }
   }
   //Many adverbs end in ly, and if the word is four letters or higher, it is classsified as adverb if it ends in ly
   int n = word.size();
   if (n >= 4 && word[n - 2] == 'l' && word[n - 1] == 'y')
   {
      return true;
   }
   return false;
}

/*
Purpose: To check if a word is a verb
Param: The word and whether it is after an auxiliary
Return: True if a word is an verb, false if it isn't
*/
bool MonsterStory::IsVerb(const string& word, bool afterAuxiliary)
{
   //Array of verbs
   string irregular[59] = {"drew", "found", "took", "came", "went", "saw", "made",
                        "said", "told", "knew", "gave", "got", "left", "kept",
                        "held", "felt", "thought", "brought", "began", "became",
                        "spoke", "wrote", "ran", "stood", "heard", "met", "sent",
                        "led", "fell", "grew", "do", "hold", "order", "remember", "strike",
                         "know", "done", "pretend", "dispute", "believe", "understand",
                         "convey", "agree", "speak", "draws", "finds", "takes", "comes",
                         "goes", "sees", "take", "writen", "add", "preserve", "deserve",
                        "excuse", "produce", "paid", "permit"};
   //Checks if the word is in the array
   for (int i = 0; i < 59; i++)
   {
      if (word == irregular[i])
      {
        return true;
      }
   }
   //Base verbs are classified as verbs if they are after an auxiliary
   if (afterAuxiliary && IsBaseVerb(word))
   {
      return true;
   }
   //Many verbs end in ing and ed
   int size = word.size();
   if (size >= 4 && (word[size - 2] == 'e' && word[size - 1] == 'd' || word[size - 3] == 'i' && word[size - 2] == 'n' && word[size -1] == 'g'))
   {
      if (word == "hundred" || word == "hatred" || word == "morning" || word == "evening" || word == "king" || word == "thing" || word == "seaweed")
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

/*
Purpose: To categorize words into grammatical categories
Param: The text on the page
Return: Void/Nothing
*/
void MonsterStory::CategorizeWords(const string& PageText)
{
   //Sentences created
   CreateSentences(PageText);
   //Iterates through the sentence word by word
   for (SentenceNode* ptr = SentenceHead; ptr != nullptr; ptr = ptr->next)
   {
      string word;
      //Iterates through the text
      for (int i = 0; i <= ptr->text.size(); i++)
      {
         //Each word
         if (i == ptr->text.size() || ptr->text[i] == ' ')
         {
            //Checks the word isn't empty
            if (word != "")
            {
               //Adds the word to a queue so earlier words are processed first
               WordCategories.push(word);
            }
            word = "";
         }
         else
         {
            //Adds text to the word
            word += ptr->text[i];
         }
      }
      //Sets each category
      WordType threeBack = ARTICLE;
      WordType twoBack = ARTICLE;
      WordType previousType = ARTICLE;
      //Counts the words seen
      int wordsSeen = 0;
      //Previous node is set to the head
      WordNode* previousNode = &StartNode;
      //Tracks the last noun and verb
      WordNode* lastNoun = nullptr;
      WordNode* lastVerb = nullptr; 
      //Words since a verb 
      int sinceVerb = 1; 
      //Entries paired
      FollowNode* pairEntry = nullptr;
      //Text generator given context
      WordNode* contentNodes[40];
      int contentCount = 0;
      //Previous word
      string previousWord;
      string lastSubject; 
      string lastVerbWord;
      //Iterates through the queue of words
      while (!WordCategories.empty())
      {
         //The original word
         string original = WordCategories.front();
         WordCategories.pop();
         //Word cleaned and converted to lowercase
         string lowercase = CleanWord(original);
         if (lowercase == "")
         {
            continue;
         }
         //Checks if a word is after an auxiliary
         bool AfterAuxiliary = (previousType == AUXILIARY);
         //Categorizes the worc by type along with words that can be multiple types
         WordType type;
         if (ResolveWords(lowercase, previousType, type, previousWord)) {}
         else if (LookupLexicon(lowercase, type)) {}
         else if (IsArticle(lowercase))            type = ARTICLE;
         else if (IsDeterminer(lowercase))     type = DETERMINER;
         else if (IsPreposition(lowercase))   type = PREPOSITION;
         else if (IsConjunction(lowercase))     type = CONJUNCTION;
         else if (IsPronoun(lowercase))     type = PRONOUN;
         else if (IsAuxiliary(lowercase))     type = AUXILIARY;
         else if (IsAdjective(lowercase))   type = ADJECTIVE;
         else if (IsAdverb(lowercase))   type = ADVERB;
         else if (IsVerb(lowercase, AfterAuxiliary)) type = VERB;
         //Nouns are words that don't fit into other categories
         else                               type = NOUN;
         //Inserts the word onto the linked list of words
         WordNode* CurrentNode = InsertWord(type, lowercase);
         int activePage = TrainingUser ? PageNumber : TrainPage;
         int sec = GetBookSection(activePage);
         CurrentNode->sectionCount[sec]++;
         if (CurrentNode->firstPage == 0 || activePage < CurrentNode->firstPage)
         {
            CurrentNode->firstPage = activePage;
         }
         if (activePage > CurrentNode->lastPage)
         {
           CurrentNode->lastPage = activePage;
         }
         if (wordsSeen > 0 && previousNode != nullptr && previousNode != &StartNode)
         {
            if (previousType >= 0 && previousType < 10 && type >= 0 && type < 10)
            {
               CurrentNode->before[previousType]++;
               previousNode->after[type]++;
               if (previousNode->word == "to")
               {
                  CurrentNode->afterToCount++;
               }
            }
         }
         if (type == NOUN && lastVerbWord != "" && lastSubject != "" && sinceVerb <= 3)
         {
            FactNode* fact = new FactNode;
            fact->subject = lastSubject;
            fact->verb = lastVerbWord;
            fact->object = lowercase;
            fact->page = TrainingUser ? PageNumber : TrainPage;
            fact->next = Facts;
            Facts = fact;
            lastVerbWord = "";      
         }
         //Adds verbs to the subjects list
         if (type == VERB)
         {
            if (lastNoun != nullptr)
            {
               AddToList(CurrentNode->subjects, lastNoun->word);
               lastSubject = lastNoun->word;     
               lastVerbWord = lowercase;         
            }
            //Trakcs the last verb
            lastVerb = CurrentNode;
            //No longer anytime since a verb
            sinceVerb = 0;
         }
         //Adds nouns and certain pronouns to the objects list
         else if (type == NOUN || (type == PRONOUN && lowercase != "my" && lowercase != "his" &&
                          lowercase != "her" && lowercase != "their"))
         {
            if (type == NOUN && lastVerb != nullptr && sinceVerb <= 5)
            {
               AddToList(lastVerb->objects, lowercase);
            }
            //Now, it is after a noun
            lastNoun = CurrentNode;
            sinceVerb++;
         }
         else
         {
            sinceVerb++;
         }
         //Adds content
         if ((type == NOUN || type == VERB || type == ADJECTIVE) &&
         lowercase.size() >= 4 && contentCount < 40)
         {
            contentNodes[contentCount] = CurrentNode;
            contentCount++;
         }
         else
         {
            if (type == PREPOSITION || type == CONJUNCTION)
            {
               lastNoun = nullptr;
            }
            sinceVerb++;
         }
         //Pairs entries when adding them
         if (previousNode != nullptr)
         {
           if (pairEntry != nullptr && !TrainingUser)
           {
              AddToList(pairEntry->followers, lowercase);
           }
           pairEntry = AddToList(previousNode->followers, lowercase);
         }
         //Sets the current node to the previous node
         previousNode = CurrentNode;
         //Checks for proper nouns
         if (type == NOUN && wordsSeen > 0 && original.size() > 3 &&
         CapitalCheck(original) && CheckForNonLetters(original))
         {
           //Adds proper nouns to the cast
           AddCast(original);
         }
         //Adds word frequencies to the trigram and 4 gram 
         if (wordsSeen >= 2)
         {
           WordTransitions[twoBack][previousType][type]++;
         }
         if (wordsSeen >= 3)
         {
            WordTransitions4[threeBack][twoBack][previousType][type]++;
         }
         //Sets the current types to the previous types
         threeBack = twoBack;
         twoBack = previousType;
         previousType = type;
         //The words seen increases
         wordsSeen++;
         if (wordsSeen > 0)
         {
            int ai = ArticleIndex(previousWord);
            if (ai >= 0 && lowercase[0] >= 'a' && lowercase[0] <= 'z')
            articleByLetter[ai][lowercase[0] - 'a']++;
         }
         previousWord = lowercase;
      }
      //Adds the previous node as a paired entry
      if (previousNode != &StartNode)
      {
         if (pairEntry != nullptr)
         {
            AddToList(pairEntry->followers, ".");
         }
         AddToList(previousNode->followers, ".");
      }
      //Adds content to the list
      for (int a = 0; a < contentCount; a++)
      {
         for (int b = a + 1; b < contentCount && b <= a + 4; b++)
         {
            AddToList(contentNodes[a]->related, contentNodes[b]->word);
            AddToList(contentNodes[b]->related, contentNodes[a]->word);
         }
      }
   }
   //Deletes the sentence that was processed
   while (SentenceHead != nullptr)
   {
      SentenceNode* next = SentenceHead->next;
      delete SentenceHead;
      SentenceHead = next;
   }
}

/*
Purpose: To insert a word onto the linked list of words
Param: The type of word and the word
Return: The node to the word
*/
WordNode* MonsterStory::InsertWord(WordType type, const string& word)
{
   //The tail is null
   WordNode* tail = nullptr;
   //Iterates through the linked list
   for (WordNode* ptr = Categories[type]; ptr != nullptr; ptr = ptr->next)
   {
      //Checks for the word
      if (ptr->word == word)
      {
         ptr->count++;
         return ptr;
      }
      tail = ptr;
   }
   //Creates a new node
   WordNode* node = new WordNode;
   //Connects the word and information about it
   node->word = word;
   node->count = 1;
   node->type = type;
   //Sets other pointers to null
   node->followers = nullptr;
   node->related = nullptr; 
   node->next = nullptr;
   node->subjects = nullptr;
   node->objects = nullptr;
   node->firstPage = 0;
   node->lastPage = 0;
   node->afterToCount = 0;
   for (int i = 0; i < 10; i++)
   {
      node->before[i] = 0;
      node->after[i] = 0;
      node->sectionCount[i] = 0;
   }
   //Categorizes the word by type
   if (tail == nullptr)
   {
      Categories[type] = node;
   }
   else
   {
      tail->next = node; 
   }
   //Returns the new node
   return node;
}

FollowNode* MonsterStory::AddToList(FollowNode*& head, const string& word)
{
   int activePage = TrainingUser ? PageNumber : TrainPage;
   int sec = (activePage - 3) * 10 / 281;
   if (sec < 0) sec = 0;
   if (sec > 9) sec = 9;
   FollowNode* tail = nullptr;
   for (FollowNode* follow = head; follow != nullptr; follow = follow->next)
   {
      if (follow->word == word)
      {
         follow->count++;
         if (activePage > 0)
         {
            if (follow->firstPage == 0 || activePage < follow->firstPage)
            {
               follow->firstPage = activePage;
            }
            follow->lastPage = activePage;
            follow->pageHits[sec]++;
         }
         if (TrainingUser)
         {
            follow->userCount++;
            follow->lastPick = PickClock;
         }
         else
         {
            follow->lastPage = TrainPage;
         }
         return follow;
      }
      tail = follow;
   }
   FollowNode* created = new FollowNode;
   created->word = word;
   created->count = 1;
   created->firstPage = (activePage > 0) ? activePage : 0;
   created->lastPage = TrainingUser ? -100 : TrainPage;
   for (int i = 0; i < 10; i++)
   {
      created->pageHits[i] = 0;
   }
   if (activePage > 0)
   {
      created->pageHits[sec] = 1;
   }
   created->lastPick = TrainingUser ? PickClock : 0;
   created->userCount = TrainingUser ? 1 : 0;
   created->followers = nullptr;
   created->next = nullptr;
   if (tail == nullptr)
      head = created;
   else
      tail->next = created;

   return created;
}

/*
Purpose: To find a follower word in the followers linked list
Param: The head of the list and the word
Return: The node to the word
*/
FollowNode* MonsterStory::FindFollower(FollowNode* head, const string& word)
{
   //Iterates through the list and checks for the word
   for (FollowNode* follow = head; follow != nullptr; follow = follow->next)
      if (follow->word == word)
         return follow;
   return nullptr;
}

/*
Purpose: To pick a word from the list, using probabilities
Param: The head of the list, the sentences, the number of prepositions in a row, the subject, and the verb
Return: The picked word
*/
string MonsterStory::PickFromList(FollowNode* head, const string& sentence, int prepRun,  WordNode* subject, WordNode* verb)
{
   //Converts the sentence to lowercase
   string convertedtolowercase = " " + ConvertToLowercase(sentence);
   //The chosen word
   string chosen = "";
   //The total of all the weights
   int total = 0;
   //Iterates through the linked lists of following words
   for (FollowNode* follow = head; follow != nullptr; follow = follow->next)
   {
      //Multiplies the weight by 10 for user words
      int weight = follow->count * 10;
      //User's last picks get prioirty
      if (follow->userCount > 0 && head != StartNode.followers)
      {
         //Age of the pick is calculated
         int age = PickClock - follow->lastPick;
         //Weight multiplied by 3 for user frequencies
         weight += follow->userCount * 3;
         //Increases the weight by second over the age of the user's pick
         weight += 60 / (1 + age);
      }
      //Increases the weight for the following word by 40
      if (follow->word.size() > 3 && FocusText.find(" " + follow->word + " ") != string::npos)
      {
         weight += 40;
      }                               
      if (follow->word.size() > 3 && Topic.find(follow->word) != string::npos)
         weight += 15; 
      int act = ActivationOf(follow->word);
      if (act > 100)
         act = 100;
      weight += act;
      if (Bias == 1 && follow->word.size() > 3 && Topic.find(follow->word) != string::npos)
      {
         weight += 40;                 
      }
      else if (Bias == 2 && follow->word.size() > 3 &&
         FocusText.find(" " + follow->word + " ") != string::npos)
      {
         weight += 40;                  
      }
      else if (Bias == 3 && follow->word.size() > 4)
      {
         for (int k = 0; k < CastSize; k++)
         {
            if (ConvertToLowercase(Cast[k].GetName()) == follow->word)
            {
               weight += 80;
               break;
            }
         }
      }                      
      if (follow->word == "." && sentence.size() < 25)
         weight = 0;
      if (prepRun >= 1)
      {
         WordNode* n = FindWord(follow->word);
         if (n != nullptr && n->type == PREPOSITION)
         {
            if (prepRun == 1)
               weight = weight / 3;    
            else
               weight = 0;              
         }
      }
      WordNode* n = FindWord(follow->word);
      if (n != nullptr)
      {
         if (n->type == NOUN || n->type == VERB || n->type == ADJECTIVE)
         {
            int rel = 0;
            for (FollowNode* r = n->related; r != nullptr; r = r->next)
            {
               if (r->word.size() > 3)
               {
                  if (convertedtolowercase.find(" " + r->word) != string::npos)
                     rel += r->count * 3;      
                 else if (FocusText.find(" " + r->word + " ") != string::npos)
                     rel += r->count;         
               }
            }
            if (rel > 80)
            rel = 80;
            weight += rel;
         }
         if (n->type == VERB && subject != nullptr &&
            FindFollower(n->subjects, subject->word) != nullptr)
            weight += 60;
         if (n->type == NOUN && verb != nullptr)
         {
            if (FindFollower(verb->objects, follow->word) != nullptr)
               weight += 60;
            else if (verb->objects != nullptr)
               weight = weight / 3;       
         }
      }                         
      if (weight > 0)
      {
         total += weight;
         if (RandomPlace(total) < weight)
            chosen = follow->word;
      }
      int section = (PageNumber - 3) * 10 / 281;
      if (section < 0) section = 0;
      if (section > 9) section = 9;
      if (weight > 0)
      {
         total += weight;
         if (RandomPlace(total) < weight)
            chosen = follow->word;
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
   FactNode* fact = ChooseFact();
   if (fact != nullptr)
   {
      sentence = ConvertToUppercase(fact->subject) + " " + fact->verb + " ";
      WordNode* vn = FindWord(fact->verb);
      FollowNode* art = (vn != nullptr) ? FindFollower(vn->followers, "the") : nullptr;
      if (art != nullptr && FindFollower(art->followers, fact->object) != nullptr)
         sentence += "the ";
      sentence += fact->object + " ";
      current = FindWord(fact->object);
      subject = FindWord(fact->subject);
      verb = vn;
      hasVerb = true;
      hasMainClauseVerb = true;
      verbCount = 1;
   }
   for (int i = 0; i < 23; i++)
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
      if (subject == nullptr && (actualType == NOUN || actualType == PRONOUN))
         subject = current;
      if (actualType == VERB)
         verb = current;
      prevWord = lowerWord;
      if (fact == nullptr && i == 0 && current->type != NOUN &&
      current->type != ARTICLE && current->type != PRONOUN)
      {
         if (StartTries < 100)
         {
            StartTries++;
            return GenerateSentence();
         }
      }
      if (lastType == PRONOUN && actualType == VERB &&
         lowerWord.size() >= 4 && lowerWord.substr(lowerWord.size() - 3) == "ing")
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
      if ((fact == nullptr && i == 0) || word == "i")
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
          || lowerLast == "some" || lowerLast == "rather" || lowerLast == "whoever"
          || lowerLast == "wherein" || lowerLast == "towards" || lowerLast == "since")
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
      Bias = (i + 1) % 4;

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
   Bias = 0;  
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

void MonsterStory::Boost(const string& word, int amount)
{
   for (FollowNode* f = Activation; f != nullptr; f = f->next)
   {
      if (f->word == word)
      {
         f->count += amount;
         if (f->count > 200)
            f->count = 200;
         return;
      }
   }
   FollowNode* created = new FollowNode;
   created->word = word;
   created->count = amount;
   created->userCount = 0;
   created->lastPick = 0;
   created->lastPage = 0;
   created->followers = nullptr;
   created->next = Activation;     
   Activation = created;
}

void MonsterStory::Activate(WordNode* node, int amount)
{
   Boost(node->word, amount);
   for (FollowNode* r = node->related; r != nullptr; r = r->next)
   {
      int spread = amount * r->count / (r->count + 4);
      if (spread >= 1)
         Boost(r->word, spread);
   }
}

void MonsterStory::ActivateText(const string& text, int amount)
{
   string w;
   for (int i = 0; i <= text.size(); i++)
   {
      if (i == text.size() || text[i] == ' ' || text[i] == '\n')
      {
         string cleaned = CleanWord(w);
         if (cleaned.size() > 3)
         {
            WordNode* node = FindWord(cleaned);
            if (node != nullptr &&
                (node->type == NOUN || node->type == VERB || node->type == ADJECTIVE))
               Activate(node, amount);
         }
         w = "";
      }
      else
         w += text[i];
   }
}

void MonsterStory::Decay()
{
   FollowNode* prev = nullptr;
   FollowNode* f = Activation;
   while (f != nullptr)
   {
      f->count = f->count * 4 / 5;
      FollowNode* next = f->next;
      if (f->count <= 0)
      {
         if (prev == nullptr)
            Activation = next;
         else
            prev->next = next;
         delete f;
      }
      else
         prev = f;
      f = next;
   }
}

// Returns a word's current activation (0 if it isn't active)
int MonsterStory::ActivationOf(const string& word)
{
   for (FollowNode* f = Activation; f != nullptr; f = f->next)
      if (f->word == word)
         return f->count;
   return 0;
}

FactNode* MonsterStory::ChooseFact()
{
   FactNode* chosen = nullptr;
   int total = 0;
   for (FactNode* f = Facts; f != nullptr; f = f->next)
   {
      int weight = 1 + ActivationOf(f->subject) + ActivationOf(f->verb) + ActivationOf(f->object);
      int d = f->page - PageNumber;
      if (d < 0) d = -d;
      if (d <= 3)
         weight += 30;                       // events near this part of the book
      total += weight;
      if (RandomPlace(total) < weight)
         chosen = f;
   }
   return chosen;
}

int MonsterStory::GetBookSection(int page) const
{
   int section = (page * 10) / 284;
   if (section < 0) section = 0;
   if (section > 9) section = 9;
   return section;
}

void MonsterStory::RecordLinkPage(FollowNode* node, int page) const
{
   if (node == nullptr) return;
   if (node->firstPage == 0 || page < node->firstPage)
   {
      node->firstPage = page;
   }
   if (page > node->lastPage)
   {
      node->lastPage = page;
   }
   node->pageHits[GetBookSection(page)]++;
}

void MonsterStory::WriteFollowerListToFile(ofstream& out, const char* label, const FollowNode* head, int limit) const
{
   out << "  " << label << ": ";
   int printed = 0;

   // Simple selection of top 'limit' nodes by count without extra containers
   const FollowNode* used[16] = {nullptr};
   if (limit > 16) limit = 16;

   for (int k = 0; k < limit; k++)
   {
      const FollowNode* best = nullptr;
      for (const FollowNode* cur = head; cur != nullptr; cur = cur->next)
      {
         bool already = false;
         for (int u = 0; u < k; u++)
         {
            if (used[u] == cur)
            {
               already = true;
               break;
            }
         }
         if (already) continue;

         if (best == nullptr || cur->count > best->count)
         {
            best = cur;
         }
      }

      if (best == nullptr || best->count <= 0) break;
      used[k] = best;

      if (printed > 0) out << ", ";
      out << best->word << " (x" << best->count << ", p." << best->firstPage << "-" << best->lastPage << ")";
      printed++;
   }

   if (printed == 0) out << "none";
   out << "\n";
}

void MonsterStory::TrainDefinitionFromBook(const string& target)
{
   const WordNode* node = FindWord(target);
   if (node == nullptr) return;

   int bestSec = 0;
   for (int s = 1; s < 10; s++)
   {
      if (node->sectionCount[s] > node->sectionCount[bestSec])
      {
         bestSec = s;
      }
   }

   const int TOP_N = 4;
   string topWords[TOP_N];
   int topCounts[TOP_N];
   GetTopFollowerWords(node->followers, topWords, topCounts, TOP_N);

   ostringstream lines;
   lines << target << " is a " << WordTypeLabel(node->type) << ". ";

   if (topWords[0] != "")
   {
      lines << target << " comes before " << topWords[0];
      if (topWords[1] != "")
      {
         lines << " and " << topWords[1];
      }
      lines << ". ";
   }

   lines << target << " appears in section " << bestSec;
   if (topWords[2] != "")
   {
      lines << " with " << topWords[2];
   }
   lines << ". ";

   CategorizeWords(lines.str());
}

void MonsterStory::WriteLearnedDefinitions(const string& filename, const string& target) const
{
   const WordNode* node = FindWord(target);
   if (node == nullptr) return;

   const int TOP_N = 5;
   string topWords[TOP_N];
   int topCounts[TOP_N];
   GetTopFollowerWords(node->followers, topWords, topCounts, TOP_N);

   ofstream out(filename.c_str(), ios::app);
   if (!out) return;

   string line = target + " is " + WordTypeLabel(node->type) + " before ";
   bool added = false;
   for (int i = 0; i < TOP_N; i++)
   {
      if (topWords[i] != "")
      {
         if (added) line += " and ";
         line += topWords[i];
         added = true;
      }
   }
   line += ".";

   out << line << "\n";
   out.close();
}

const WordNode* MonsterStory::FindWord(const string& word) const
{
   for (int c = 0; c < 10; c++)
   {
      for (const WordNode* cur = Categories[c]; cur != nullptr; cur = cur->next)
      {
         if (cur->word == word)
         {
            return cur;
         }
      }
   }
   return nullptr;
}

string MonsterStory::WordTypeLabel(WordType t) const
{
   switch (t)
   {
      case ARTICLE:     return "ARTICLE";
      case DETERMINER:  return "DETERMINER";
      case PREPOSITION: return "PREPOSITION";
      case CONJUNCTION: return "CONJUNCTION";
      case PRONOUN:     return "PRONOUN";
      case AUXILIARY:   return "AUXILIARY";
      case ADJECTIVE:   return "ADJECTIVE";
      case ADVERB:      return "ADVERB";
      case VERB:        return "VERB";
      case NOUN:        return "NOUN";
      default:          return "OTHER";
   }
}

void MonsterStory::GetTopFollowerWords(const FollowNode* head,
                                      string topWords[],
                                      int topCounts[],
                                      int maxCount) const
{
   for (int i = 0; i < maxCount; i++)
   {
      topWords[i] = "";
      topCounts[i] = 0;
   }

   for (const FollowNode* cur = head; cur != nullptr; cur = cur->next)
   {
      if (cur->word == "" || cur->word == ".")
      {
         continue;
      }

      int insertAt = -1;
      for (int i = 0; i < maxCount; i++)
      {
         if (cur->count > topCounts[i])
         {
            insertAt = i;
            break;
         }
      }

      if (insertAt != -1)
      {
         for (int j = maxCount - 1; j > insertAt; j--)
         {
            topWords[j] = topWords[j - 1];
            topCounts[j] = topCounts[j - 1];
         }
         topWords[insertAt] = cur->word;
         topCounts[insertAt] = cur->count;
      }
   }
}

// Average before/after fingerprint of the words in one category
// profile[0-9] = categories before the word, profile[10-19] = categories after it
void MonsterStory::BuildProfile(WordType type, double profile[20])
{
   for (int k = 0; k < 20; k++)
      profile[k] = 0;
   int used = 0;
   for (WordNode* n = Categories[type]; n != nullptr; n = n->next)
   {
      if (n->count < 8)
         continue;
      double b = 0, a = 0;
      for (int t = 0; t < 10; t++)
      {
         b += n->before[t];
         a += n->after[t];
      }
      if (b < 5 || a < 5)
         continue;
      // NOUN is the fallback list, so only trust nouns that clearly follow articles
      if (type == NOUN &&
          n->before[ARTICLE] + n->before[DETERMINER] + n->before[ADJECTIVE] < 0.4 * b)
         continue;
      for (int t = 0; t < 10; t++)
      {
         profile[t] += n->before[t] / b;
         profile[10 + t] += n->after[t] / a;
      }
      used++;
   }
   if (used > 0)
      for (int k = 0; k < 20; k++)
         profile[k] /= used;
}

// How closely a word's fingerprint matches a profile (1 = identical, 0 = opposite)
double MonsterStory::Match(const WordNode* n, const double profile[20]) const
{
   double b = 0, a = 0;
   for (int t = 0; t < 10; t++)
   {
      b += n->before[t];
      a += n->after[t];
   }
   if (b < 1 || a < 1)
      return 0;
   double gap = 0;
   for (int t = 0; t < 10; t++)
   {
      double d1 = n->before[t] / b - profile[t];
      double d2 = n->after[t] / a - profile[10 + t];
      gap += (d1 < 0 ? -d1 : d1) + (d2 < 0 ? -d2 : d2);
   }
   return 1.0 - gap / 4.0;
}

// Moves NOUN-list words that behave like verbs, adjectives or adverbs into those lists
// Each promotion is remembered in LearnedWords.txt so the next run starts smarter
// Returns how many words were promoted
int MonsterStory::PromoteLearnedWords()
{
   double verbP[20], adjP[20], advP[20], nounP[20];
   BuildProfile(VERB, verbP);
   BuildProfile(ADJECTIVE, adjP);
   BuildProfile(ADVERB, advP);
   BuildProfile(NOUN, nounP);
   ofstream log("LearnedWords.txt", ios::app);
   int promoted = 0;
   WordNode* prev = nullptr;
   WordNode* ptr = Categories[NOUN];
   while (ptr != nullptr)
   {
      WordNode* next = ptr->next;
      bool isName = false;
      for (int k = 0; k < CastSize; k++)
         if (ConvertToLowercase(Cast[k].GetName()) == ptr->word)
            isName = true;
      WordType best = NOUN;
      if (ptr->count >= 8 && !isName)
      {
         double bestScore = Match(ptr, nounP) + 0.06;   // must beat "noun" by a margin
         double s = Match(ptr, verbP);
         if (ptr->afterToCount * 3 >= ptr->count)
            s += 0.1;                                   // often follows "to"
         if (s > bestScore) { bestScore = s; best = VERB; }
         s = Match(ptr, adjP);
         if (s > bestScore) { bestScore = s; best = ADJECTIVE; }
         s = Match(ptr, advP);
         if (s > bestScore) { bestScore = s; best = ADVERB; }
      }
      if (best != NOUN)
      {
         if (prev == nullptr) Categories[NOUN] = next; else prev->next = next;
         ptr->next = nullptr;
         ptr->type = best;
         WordNode* tail = Categories[best];
         if (tail == nullptr) Categories[best] = ptr;
         else { while (tail->next != nullptr) tail = tail->next; tail->next = ptr; }
         AddLexicon(ptr->word, best);
         if (log) log << ptr->word << " " << best << "\n";
         promoted++;
      }
      else
         prev = ptr;
      ptr = next;
   }
   return promoted;
}

void MonsterStory::AddLexicon(const string& word, WordType type)
{
   LexNode* node = new LexNode;
   node->word = word;
   node->type = type;
   node->next = Lexicon;
   Lexicon = node;
}

bool MonsterStory::LookupLexicon(const string& word, WordType& type)
{
   for (LexNode* n = Lexicon; n != nullptr; n = n->next)
      if (n->word == word) { type = n->type; return true; }
   return false;
}

// Loads words learned in earlier runs (never articles)
void MonsterStory::LoadLexicon(const string& filename)
{
   ifstream in(filename.c_str());
   string w;
   int t;
   while (in >> w >> t)
      if (t >= 0 && t < 10 && t != ARTICLE)
         AddLexicon(w, static_cast<WordType>(t));
}

// Returns 0 for "the", 1 for "a", 2 for "an", and -1 for anything else
int MonsterStory::ArticleIndex(const string& word)
{
   if (word == "the") return 0;
   if (word == "a") return 1;
   if (word == "an") return 2;
   return -1;
}

// Scores each article for the blank between prev and next
// score = P(article | previous word) * P(first letter | article) * word-level lift
void MonsterStory::ScoreArticles(const string& prev, const string& next, double score[3])
{
   string names[3] = {"the", "a", "an"};
   WordNode* prevNode = prev.empty() ? &StartNode : FindWord(prev);
   double toTotal = 0, toArt[3] = {0, 0, 0};
   if (prevNode != nullptr)
   {
      for (FollowNode* f = prevNode->followers; f != nullptr; f = f->next)
      {
         int idx = ArticleIndex(f->word);
         if (idx >= 0) { toArt[idx] = f->count; toTotal += f->count; }
      }
   }
   for (int a = 0; a < 3; a++)
   {
      double pPrev = (toArt[a] + 0.5) / (toTotal + 1.5);
      double letterTotal = 0;
      for (int L = 0; L < 26; L++)
         letterTotal += articleByLetter[a][L];
      double pLetter = 1.0 / 26;
      if (!next.empty() && next[0] >= 'a' && next[0] <= 'z')
         pLetter = (articleByLetter[a][next[0] - 'a'] + 1) / (letterTotal + 26);
      double lift = 1.0;
      WordNode* art = FindWord(names[a]);
      if (art != nullptr)
      {
         double artTotal = 0;
         for (FollowNode* f = art->followers; f != nullptr; f = f->next)
            artTotal += f->count;
         FollowNode* seen = FindFollower(art->followers, next);
         if (seen != nullptr)
            lift = 1.0 + 200.0 * seen->count / (artTotal + 1);   // dial
      }
      score[a] = pPrev * pLetter * lift;
   }
}

// Lets the player type a sentence with ___ where an article goes
// The program guesses, the player corrects it, and the filled sentence becomes training data
void MonsterStory::ArticleLesson()
{
   string names[3] = {"the", "a", "an"};
   cout << "Type a sentence with ___ where an article goes (or type back)." << endl;
   while (true)
   {
      cout << "Sentence: ";
      string line;
      getline(cin, line);
      if (ConvertToLowercase(line) == "back")
         return;
      size_t pos = line.find("___");
      if (pos == string::npos)
      {
         cout << "I need ___ in the sentence." << endl;
         continue;
      }
      string beforeText = line.substr(0, pos);
      string afterText = line.substr(pos + 3);
      istringstream beforeIn(beforeText), afterIn(afterText);
      string w, last, first;
      while (beforeIn >> w)
         last = w;
      afterIn >> first;
      string prev = CleanWord(last);
      string next = CleanWord(first);

      double score[3];
      ScoreArticles(prev, next, score);
      int guess = 0;
      for (int a = 1; a < 3; a++)
         if (score[a] > score[guess])
            guess = a;
      double sum = score[0] + score[1] + score[2];
      cout << "I think: " << names[guess] << " (" << static_cast<int>(100 * score[guess] / sum) << "%)" << endl;

      int correct = -1;
      while (correct < 0)
      {
         cout << "Enter y if right, or the / a / an for the right one: ";
         string answer;
         getline(cin, answer);
         answer = ConvertToLowercase(answer);
         if (answer == "y") correct = guess;
         else correct = ArticleIndex(answer);
         if (correct < 0)
            cout << "Please enter y, the, a, or an." << endl;
      }
      LessonsTotal++;
      if (correct == guess)
         LessonsRight++;

      string filled = beforeText + names[correct] + afterText;
      PickClock++;
      TrainingUser = true;
      CategorizeWords(filled);
      if (correct != guess)
         CategorizeWords(filled);        // learn harder from a mistake
      TrainingUser = false;
      ofstream out("TypedSentences.txt", ios::app);
      if (out)
         out << filled << "\n";
      cout << "Learned. Score so far: " << LessonsRight << " of " << LessonsTotal << endl;
   }
}