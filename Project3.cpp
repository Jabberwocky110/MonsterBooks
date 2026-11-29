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

bool Triffid::operator^(const Triffid& other) const
{
   return Name < other.Name;
}

void Triffid::ReadMonsterFile(ifstream& in)
{

}