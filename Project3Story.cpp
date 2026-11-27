#include "Project3Story.h"
#include <iostream>
#include <stack>
#include <fstream>
#include <stdexcept>

void TriffidStory::ReadStoryFile()
{
   for (int i = 279; i > 6; i--)
   {
      CurrentNextPages.push(i);
   }
}

string TriffidStory::ReadPage()
{
   ReadStoryFile(); 
   int pageNumber = CurrentNextPages.top();
    ifstream file("C:/Users/ivysl/MonsterBooks/Gulliver's_Travels-Jonathan_Swift.pdf", ios::binary);
    string Data;
    char FileCharacter;
    try
    {
       if (!file)
       {
          throw runtime_error("File not found");
       }
       else
       {
         while(file.get(FileCharacter))
         {
            Data += FileCharacter;
         }
         file.close();
         size_t position = Data.find("/Kids[");
         cout << Data.substr(position, 100);
         if (position == string::npos)
         {
            throw runtime_error("Page not found");
         }
       } 
    }
    catch(const exception& e)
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

