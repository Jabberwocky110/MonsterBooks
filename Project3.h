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
          int MonsterCounts[5];
          string Name;
   public:
          Triffid();
          Triffid(const string& name); 
          ~Triffid();
          string GetName() const;
          char ValidateInput();
          void PrintOptionsMenu();
          string LoadProgressFile();
          void WriteToMonsterFile(const string& option);
          void ClearProgress();
          void AddMonster(MonsterType type);
          void DeleteMonster(MonsterType type);
          void BattleMonster(MonsterType type);
          bool operator^(const Triffid& other) const;
};

#endif
