#ifndef TRIFFIDSTORY_H
#define TRIFFIDSTORY_H

#include "Project3.h"
#include <stack>
#include <string>

using namespace std;

class TriffidStory
{
   private:
          stack<int> PreviousPages;
          stack<int> CurrentNextPages;
          struct SentenceNode
          {
             string text;
             SentenceNode* next;
          };
          SentenceNode* SentenceHead;
   public:
          TriffidStory();
          ~TriffidStory();
          void PageNavigation(bool direction);
          string ReadPage();
          void ReadStoryFile();
          string GetPageText(int PageNumber);
          void CreateSentences(const string& PageText);
          bool isAbbreviation(const string& currentText);
          void AppendSentence(SentenceNode*& head, SentenceNode*& tail, const string& text);
          bool SearchPage(const string& PageText);
          MonsterType MonsterAppears(int Number); 
          void StoryChoice();
          void PrintText();
};

#endif