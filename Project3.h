/*
File Name: Project3.h
Programmer: Ivy Slusser
Course: CSC1720 Section 1
Date: November 29, 2026
Path: /home/students/islusser/CSC1720/slusserDragonDrop.cpp
Description: This header contains information relevant to the monsters in the story, the user input, and the file that saves the user's progress
Help received: N/A
*/

//Header guards
#ifndef MONSTER_H
#define MONSTER_H
//Include string for strings
#include <string>
//Included for file input and output
#include <fstream>
//Included for input and output
#include <iostream>
//Included for exceptions
#include <stdexcept>
using namespace std;

//Types of monsters that appear in the story
enum MonsterType {LILLIPUTIAN, BROBDINGNAGIAN, LAPUTAN, YAHOO, HOUYHNHNM};

class Monster
{
   private:
          //Numbers of monster appearances starts at 0 for all of the monsters
          int MonsterCounts[5] = {0};
          //Name of person or place appearing in the story
          string Name; 
   public:
          //Default constructor
          Monster();
          //Sets the name
          Monster(const string& name);
          //Destructor 
          ~Monster();
          //Returns the monster's name
          string GetName();
          //Validates the user's input
          char ValidateInput();
          //Prints the menu of the user's options
          void PrintOptionsMenu();
          //Loads the file of the user's information
          string LoadProgressFile(ifstream& in);
          //Saves information in the user's file
          void WriteToMonsterFile(const string& option);
          //Clears the user's file so they can restart
          void ClearProgress();
          //Adds a monster appearance
          void AddMonster(MonsterType type);
          //Deletes a monster upon battling
          void DeleteMonster(MonsterType type);
          void BattleMonster(MonsterType type);
          //Overloaded alphabetical comparison operator
          bool operator^(const Monster& other);
};

#endif
