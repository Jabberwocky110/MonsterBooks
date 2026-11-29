#ifndef TRIFFID_H
#define TRIFFID_H
//Include string for strings
#include <string>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace std;

enum MonsterType {LILLIPUTIAN, BROBDINGNAGIAN, LAPUTAN, YAHOO, HOUYHNHNM};

class Triffid
{
   private:
          int MonsterNumber;
          string Name;
   public:
          Triffid();
          Triffid(const string& name); 
          Triffid(int number);
          ~Triffid();
          string GetName() const;
          char ValidateInput();
          void PrintOptionsMenu();
          string LoadProgressFile();
          void WriteToMonsterFile(const string& option);
          void ClearProgress();
          void AddHeroCharacter();
          void DeleteTriffid();
          void BattleTriffids();
          bool operator^(const Triffid& other) const;
};

#endif
