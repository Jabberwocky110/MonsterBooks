#include "Project3Story.h"
#include <iostream>
#include <string>

using namespace std;

void setup()
{
    TriffidStory story;
    story.ReadStoryFile();
}

int main()
{
   setup();
   return 0;
}