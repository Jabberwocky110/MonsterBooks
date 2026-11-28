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

