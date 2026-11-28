#include "Project3Story.h"
#include <iostream>
#include <stack>
#include <fstream>
#include <stdexcept>
#include <sstream>

TriffidStory::TriffidStory()
{
   SentenceHead = nullptr;
}

TriffidStory::~TriffidStory()
{
   while (SentenceHead != nullptr)
   {
      SentenceNode* next = SentenceHead->next;
      delete SentenceHead;
      SentenceHead = next;
   }
}

string TriffidStory::GetPageText(int PageNumber)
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

void TriffidStory::PageNavigation(bool direction)
{
   if (direction)
   {
      PreviousPages.push(CurrentNextPages.top());
      CurrentNextPages.pop();
   }
   else
   {
      CurrentNextPages.push(PreviousPages.top());
      PreviousPages.pop();
   }
}

bool TriffidStory::isAbbreviation(const string& currentText)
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

void TriffidStory::AppendSentence(SentenceNode*& head, SentenceNode*& tail, const string& text)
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

void TriffidStory::CreateSentences(const string& pageText)
{
    SentenceNode* tail = nullptr;
    for (size_t i = 0; i < pageText.size();)
    {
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

void TriffidStory::ReadStoryFile()
{
   for (int i = 283; i > 2; i--)
   {
      CurrentNextPages.push(i);
   }
   PageNavigation(1);
   string page = GetPageText(CurrentNextPages.top());
   cout << "Page Text retrieved. " << endl;
   CreateSentences(page);
   cout << "Sentences created " << endl;
   cout << "Top page: " << CurrentNextPages.top() << endl;
   cout << "Page length: " << page.size() << endl;
   int index = 0;
   for (SentenceNode* p = SentenceHead; p != nullptr; p = p->next)
   {
      cout << p->text << endl;
   }
}

bool TriffidStory::SearchPage(const string& PageText)
{
   string words[5] = {"Lilliput", "Yahoo", "Brobdingnag", "Laput", "Houyhnhnm"};
   for (int i = 0; i < 5; i++)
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
            return MonsterAppears(i);
         }
      }
   }
   return false;
}

MonsterType TriffidStory::MonsterAppears(int Number)
{
   switch (Number)
   {
     case 0: return LILLIPUTIAN;
     case 1: return BROBDINGNAGIAN;
     case 2: return LAPUTAN;
     case 3: return YAHOO;
     case 4: return HOUYHNHNM;
   }
}

