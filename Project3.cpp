/*
File Name: Project3.cpp
Programmer: Ivy Slusser
Course: CSC1720 Section 1
Date: November 29, 2026
Path: /home/students/islusser/CSC1720/Project3.cpp
Description: This saves the options the user picked in the story and contains functions relating to the monsters. 
Help received: N/A
Compile: g++ Project3Story.cpp Project3.cpp test.cpp -o test.out
Execute: ./test.out
*/

#include "Project3.h"
//Include string for strings
#include <string>
//Included for input and output
#include <iostream>

using namespace std;

//Default constructor for the Monster class
Monster::Monster()
{
   //The monster's name is set
   Name = "";
}

//This constructor sets the monster's name to the monster found
Monster::Monster(const string& name) 
{ 
   Name = name; 
}

//Blank Destructor
Monster::~Monster()
{
   
}

/*
Purpose: To return the name of the monster in the story
Param: N/A
Return: The name of the monster found
*/
string Monster::GetName()
{
   return Name;
}

/*
Purpose: To print the menu of ride options
Param: N/A
Return: Void/Nothing
*/
void Monster::PrintOptionsMenu()
{
   //Prints 5 options
   cout << "E) " << "Enter E to exit the story and save your progress" << endl;
   cout << "F) " << "Enter F to print the cast of the story in alphabetical order" << endl;
   cout << "N) " << "Enter N to move to the next page" << endl;
   cout << "P) " << "Enter P to move to the previous page" << endl;
   cout << "R) " << "Enter R to restart the story" << endl;
}

/*
Purpose: To validate the user's input
Param: N/A
Return: Valid input
*/
char Monster::ValidateInput()
{
   //Continues until valid input is entered
   do
   {
      try
      {
         //User's input as a string
         string input;
         //User enters a letter
         cout << "Enter a letter: ";
         //Gets the entire line to solve the user entering multiple letters
         getline(cin, input);
         //Checks if the user didn't enter anything
         if (input.empty())
         {
            //Throws the error
            throw runtime_error("Please enter a letter.");
         }
         if (input.size() > 1)
         {
            throw runtime_error("Please enter only a single letter.");
         }
         //Takes the first letter of the user's input
         char choice = input[0];
         //Checks if the letter was lowercase
         if (choice >= 'a' && choice <= 'z')
         {
            //Converts lowercase letters to uppercase
            choice = choice - 32;
         }
         //Checks if the letter was an allowed letter
         if (choice == 'A' || choice == 'B' || choice == 'C' || choice == 'D' || choice =='F' ||
             choice == 'N' || choice == 'P' || choice == 'R' || choice == 'E' || choice == 'T')
         {
            //Returns valid input
            return choice;
         }
         //All other characters are invalid
         else
         {
             throw runtime_error("Enter A, B, C, D, F, N, P, R, or E.");
         }
      }
      catch (exception& e)
      {
         //Prints the error and allows the user to reenter input
         cout << e.what() << endl;
      }
   }
   while(true);
}

/*
Purpose: To load the file containing previous choices by the user and use that as data for the generator
Param: The file input stream
Return: A line from the file
*/
string Monster::LoadProgressFile(ifstream& in)
{
   //Line from the file
   string line;
   //Gets the line from the file
   while (getline(in, line))
   {
      //Checks if the file is empty
      if (!line.empty())
      {
         return line;
      }
      else
      {
         //Checks if the line was blank
         continue;
      }
   }
   //Returns nothing when the file is empty
   return "";
}

/*
Purpose: To write each of the user's options to the file
Param: The optio being written to the file
Return: Void/Nothing
*/
void Monster::WriteToMonsterFile(const string& option)
{
   //Output stream
   ofstream out("ProgressFile.txt", ios::app);
   //Throws an error if progress can't be saved
   if (!out)
   {
      throw runtime_error("Could not save your progress.");
   }
   else
   {
      //Assigns the option to the file line
      string Line = option;
      //Iterates through the line, adding each character
      for (int i = 0; i < Line.size(); i++)
      {
        //Checks from new lines and replaces them with spaces
        if (Line[i] == '\n')
        {
           Line[i] = ' ';
        }
      }
      //Adds the line to the file
      out << Line << endl;
   }
}

/*
Purpose: Clears the user's progress if they want to restart the story
Param: N/A
Return: Void/Nothing
*/
void Monster::ClearProgress()
{
   //Clears the file by creating a new output stream
   ofstream out("ProgressFile.txt");
   if (!out)
   {
      throw runtime_error("Could not clear progress file.");
   }
}

/*
Purpose: Adds a monster by sighting
Param: The type of monster
Return: Void/Nothing
*/
void Monster::AddMonster(MonsterType type)
{
   //Adds the monster sighting by increasing the count of it in the array
   MonsterCounts[type]++;
}

/*
Purpose: Deletes a monster sighting from the array
Param: The type of monster
Return: Void/Nothing
*/
void Monster::DeleteMonster(MonsterType type)
{
   //Checks if there is a monster in the array
   if (MonsterCounts[type] != 0)
   {
      //Removes the monster
      MonsterCounts[type]--;
   }
   else
   {
      //If there wasn't a monster of that type, it prints there were no monsters
      cout << "No Monsters of that type" << endl;
   }
}

/*
Purpose: Overloaded operator that aids in the monster bubble sorting
Param: The monster
Return: True if the monster's name comes before the other monster's alphabetically
*/
bool Monster::operator^(const Monster& other)
{
   return Name < other.Name;
}
