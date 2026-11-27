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
          string ReadPage(int pageNumber);
          void ReadStoryFile();
          void StoryChoice();
          void PrintText();
};

#endif