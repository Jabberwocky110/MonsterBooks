#include "Project3Story.h"
#include <iostream>
#include <stack>
#include "nanopdf-main/src/nanopdf.hh"
#include <fstream>
#include <iterator>
#include <cstdint>
#include <stdexcept>

string TriffidStory::ReadPage(int pageNumber)
{
    ifstream file("C:/Users/ivysl/MonsterBooks/Gulliver's_Travels-Jonathan_Swift.pdf", ios::binary);
    try
    {
       if (!file)
       {
          throw runtime_error("File not found");
       }
       else
       {
         string pdfData((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
         nanopdf::Pdf pdf;
         nanopdf::ParseResult result = nanopdf::parse_pdf(reinterpret_cast<const uint8_t*>(pdfData.data()), pdfData.size(), &pdf);
         if (!result.success)
         {
           cout << result.error << endl;
           throw runtime_error("Unsuccessful in opening file");
         }
         else
         {
            const nanopdf::Page* page = pdf.get_page(pageNumber);
            if (page == nullptr)
            {
               throw runtime_error("Invalid page number");
            }
            return nanopdf::extract_text_from_page(pdf, *page);
         }
       } 
    }
    catch(const exception& e)
    {
      cout << e.what() << endl;
      return "";
    }   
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