#include "Project3Story.h"
#include <iostream>
#include <stack>
#include <fstream>
#include <stdexcept>
#include <sstream>

TriffidStory::TriffidStory()
{
   SentenceNode* SentenceHead = nullptr;
}

TriffidStory::~TriffidStory()
{
   SentenceNode* head;
   while (head != nullptr)
    {
        SentenceNode* next = head->next;
        delete head;
        head = next;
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
   catch(runtime_error &e)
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
   for (size_t i = currentText.size(); i < 0; i--)
   {
      if (currentText[i] == ' ')
      {
         if (currentText.size() - currentText[i] > 3)
         {
            return false;
         }
         else
         {
            return true;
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
    SentenceNode* head = nullptr;
    SentenceNode* tail = nullptr;
    string current;
    current += pageText[0];
    for (size_t i = 0; i < pageText.size();)
    {
      for (size_t j = 1; i + j < pageText.size(); j++)
      {
        char PageCharacter = pageText[i + j];
        if (PageCharacter == '\n')
        {
           PageCharacter = ' ';
        }
        current += PageCharacter;
        if ((PageCharacter == '.' || PageCharacter == '?' || PageCharacter == '!') && !isAbbreviation(current))
        {
            break;
        }
        i += j;
      }
      if (!current.empty())
      {
       AppendSentence(head, tail, current);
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
   CreateSentences(page);
   int index = 0;
   for (SentenceNode* p = SentenceHead; p != nullptr; p = p->next)
   {
      cout << index++ << ": " << p->text << endl;
   }
}
