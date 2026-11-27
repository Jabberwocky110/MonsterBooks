#include "Project3Story.h"
#include <iostream>
#include <stack>
#include "nanopdf-main/src/nanopdf.hh"
#include <fstream>
#include <iterator>
#include <cstdint>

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