#ifndef TRIFFID_H
#define TRIFFID_H
//Include string for strings
#include <string>
#include <fstream>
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
          void PrintOptionsMenu();
          void ReadMonsterFile(ifstream& in);
          void AddHeroCharacter();
          void DeleteTriffid();
          void BattleTriffids();
          bool operator^(const Triffid& other) const;
};

#endif
