#ifndef TRIFFIDSTORY_H
#define TRIFFIDSTORY_H

#include <stack>
#include <string>

using namespace std;

class TriffidStory
{
   private:
           stack<int> PreviousPages;
           stack<int> CurrentNextPages;
   public:
          void PageNavigation(bool direction);
          string ReadPage();
          void ReadStoryFile();
          string GetPageText(int PageNumber);
          void StoryChoice();
          void PrintText();
};

#endif