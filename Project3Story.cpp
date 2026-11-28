#include "Project3Story.h"
#include <iostream>
#include <stack>
#include <fstream>
#include <stdexcept>
#include <sstream>

void TriffidStory::ReadStoryFile()
{
   for (int i = 283; i > 2; i--)
   {
      CurrentNextPages.push(i);
   }
   cout << GetPageText(CurrentNextPages.top()) << endl;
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

void TriffidStory::CreateSentences(const string& pageText)
{
    SentenceNode* head = nullptr;
    SentenceNode* tail = nullptr;
    string current;
    for (size_t i = 0; i < pageText.size(); i++)
    {
      for (size_t j = 1; j < pageText.size(); j++)
      {
        char PageCharacter = pageText[i];
        if (PageCharacter == '\n')
        {
           PageCharacter = ' ';
        }
        current += PageCharacter;
        if (PageCharacter == '.' || PageCharacter == '?' || PageCharacter == '!' && (!isAbbreviation(current)))
        {
            break;
        }
      }
   }
}

// Adds a new node holding text to the end of the list
// head, tail: passed by reference so the caller's pointers stay correct
void TriffidStory::AppendSentence(SentenceNode*& head, SentenceNode*& tail, const string& text)
{
    SentenceNode* node = new SentenceNode;
    node->text = text;
    node->next = nullptr;

    // If the list is empty, the new node is both head and tail
    // Otherwise link it after the tail, then move tail
    //    (your code here)
}

// Deletes every node in the list so no memory leaks
void TriffidStory::FreeSentences(SentenceNode* head)
{
    //    (your code here: walk the list, save next before deleting)
}

For the test:

cpp
string page = CleanPage(GetPageText(CurrentNextPages.top()));
SentenceNode* sentences = SplitSentences(page);

int index = 0;
for (SentenceNode* p = sentences; p != nullptr; p = p->next)
    cout << index++ << ": " << p->text << endl;

FreeSentences(sentences);