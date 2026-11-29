#include "Project3.h"
#include <string>
#include <iostream>

using namespace std;

Triffid::Triffid()
{
   Name = "";
}

Triffid::Triffid(const string& name) 
{ 
   Name = name; 
}

Triffid::Triffid(int Number)
{
   MonsterNumber = Number;
}

Triffid::~Triffid()
{
   
}

string Triffid::GetName() const
{
   return Name;
}

void Triffid::PrintOptionsMenu()
{
   cout << "E) " << "Enter E to exit the story and save your progress" << endl;
   cout << "F) " << "Enter F to print the cast of the story in alphabetical order" << endl;
   cout << "N) " << "Enter N to move to the next page" << endl;
   cout << "P) " << "Enter P to move to the previous page" << endl;
   cout << "R) " << "Enter R to restart the story" << endl;
}

char Triffid::ValidateInput()
{
   do
   {
      try
      {
         string input;
         cout << "Enter a letter: ";
         getline(cin, input);
         if (input.empty())
         {
            throw runtime_error("Please enter a letter.");
         }
         char choice = input[0];
         if (choice >= 'a' && choice <= 'z')
         {
            choice = choice - 32;
         }
         if (choice == 'A' || choice == 'B' || choice == 'C' || choice == 'D' ||
             choice == 'N' || choice == 'P' || choice == 'R' || choice == 'E')
         {
            return choice;
         }
         else
         {
             throw runtime_error("Enter A, B, C, D, N, P, R, or E.");
         }
      }
      catch (exception& e)
      {
         cout << e.what() << endl;
      }
   }
   while(true);
}

bool Triffid::operator^(const Triffid& other) const
{
   return Name < other.Name;
}

void Triffid::ReadMonsterFile(ifstream& in)
{

}