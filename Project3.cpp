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
         if (choice == 'A' || choice == 'B' || choice == 'C' || choice == 'D' || choice =='F' ||
             choice == 'N' || choice == 'P' || choice == 'R' || choice == 'E')
         {
            return choice;
         }
         else
         {
             throw runtime_error("Enter A, B, C, D, F, N, P, R, or E.");
         }
      }
      catch (exception& e)
      {
         cout << e.what() << endl;
      }
   }
   while(true);
}

string Triffid::LoadProgressFile()
{
   ifstream in("progress.txt");
   if (!in)
   {
      return "";
   }
   string line;
   while (getline(in, line))
   {
      if (line != "")
      {
         return line;
      }
      else
      {
         return "";
      }
   }
   return "";
}

void Triffid::WriteToMonsterFile(const string& option)
{
   ofstream out("ProgressFile.txt", ios::app);
   if (!out)
   {
      throw runtime_error("Could not save your progress.");
   }
   else
   {
      string Line = option;
      for (int i = 0; i < Line.size(); i++)
      {
        if (Line[i] == '\n')
        {
           Line[i] = ' ';
        }
      }
      out << Line << endl;
   }
}

void Triffid::ClearProgress()
{
   ofstream out("ProgressFile.txt");
   if (!out)
   {
      throw runtime_error("Could not clear progress file.");
   }
}

bool Triffid::operator^(const Triffid& other) const
{
   return Name < other.Name;
}
