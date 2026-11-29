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

bool Triffid::operator^(const Triffid& other) const
{
   return Name < other.Name;
}

void Triffid::ReadMonsterFile()
{

}