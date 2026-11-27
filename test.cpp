#include "Project3Story.h"
#include <iostream>
#include <string>

using namespace std;

void setup()
{
    TriffidStory story;
    string pageText = story.ReadPage();
    cout << pageText << endl;
}

int main()
{
   setup();
   return 0;
}