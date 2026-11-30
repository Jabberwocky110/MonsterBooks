#include "Project3Story.h"
#include <iostream>
#include <stack>
#include <fstream>
#include <stdexcept>
#include <sstream>

TriffidStory::TriffidStory()
{
   SentenceHead = nullptr;
   Counter = 0;
   for (int i = 0; i < 9; i++)
   {
      Categories[i] = nullptr;
   }
   for (int a = 0; a < 9; a++)
   {
     for (int b = 0; b < 9; b++)
     {
        for (int c = 0; c < 9; c++)
        {
           WordTransitions[a][b][c] = 0;
        }
     }
   }
   for (int a = 0; a < 9; a++)
   {
      for (int b = 0; b < 9; b++)
      {
         for (int c = 0; c < 9; c++)
         {
            for (int d = 0; d < 9; d++)
            {
               WordTransitions4[a][b][c][d] = 0;
            }
         }
      }
   }
   Cast = new Triffid[1];
   CastSize = 0; 
   CastCapacity = 1;
   StartTries = 0;
}

TriffidStory::~TriffidStory()
{
   while (SentenceHead != nullptr)
   {
      SentenceNode* next = SentenceHead->next;
      delete SentenceHead;
      SentenceHead = next;
   }
   for (int i = 0; i < 9; i++)
   {
      while (Categories[i] != nullptr)
      {
         FreeFollowers(Categories[i]->followers);
         FreeFollowers(Categories[i]->related);
         WordNode* next = Categories[i]->next;
         delete Categories[i];
         Categories[i] = next;
      }
   }
   delete[] Cast;
}

void TriffidStory::Setup()
{
   Triffid menu;
   string text = menu.LoadProgressFile();
   int progressReads = 0;
   string lastProgress = "";
   while (text != "" && text != lastProgress && progressReads < 500)
   {
     CategorizeWords(text);
     lastProgress = text;
     text = menu.LoadProgressFile();
     progressReads++;
   }
   ReadStoryFile();
   for (int i = 3; i < 278; i++)
   {
      PageNumber = i;
      string PageText = CleanPage(GetPageText());
      CategorizeWords(PageText);
   }
   SortCast();
   PageNumber = CurrentNextPages.top();
   bool running = true;
   do
   {
      string response = GenerateSentence();
      cout << response << endl;
      string options[4];
      GenerateOptions(options);
      TriggerMonster(response);
      menu.PrintOptionsMenu();
      char input = menu.ValidateInput();
      switch (input)
      {
         case 'A':
         case 'B':
         case 'C':
         case 'D':
         {
            string option = options[input - 'A'];
            Topic = option;
            try
            {
               menu.WriteToMonsterFile(option);
               CategorizeWords(option);
               CategorizeWords(Topic);
            }
            catch (exception& e)
            {
               cout << e.what() << endl;
            }
            break;     
         }
         case 'E':
                  running = false;
                  break;
         case 'F':
                 PrintCast();
                 break;
         case 'N':
                 PageNavigation(true);
                 break;
         case 'P':
                 PageNavigation(false);
                 break;
         case 'R':
                 menu.ClearProgress();
                 break;
      }
   }
   while(running);
}

void TriffidStory::TriggerMonster(const string& response)
{
   MonsterType found;
   if (!SearchPage(ConvertToLowercase(response), found))
   {
      return;
   }
   MonsterTracker.AddMonster(found);
   if (RandomPlace(3) == 0)
   {
      string names[5] = {"Lilliputian", "Brobdingnagian", "Laputan", "Yahoo", "Houyhnhnm"};
      cout << "You battled the " << names[found] << ". It is gone." << endl;
   }
}

string TriffidStory::CleanPage(const string& PageText)
{
   string ImprovedText;
   for (int i = 0; i < PageText.size(); i++)
   {
      unsigned char check = PageText[i];
      if (check  >= 32 || check == '\n')
      {
         ImprovedText += PageText[i];
      }
   }
   ReplaceInvalidCharacters(ImprovedText, "\xE2\x80\x99", "'");
   ReplaceInvalidCharacters(ImprovedText, "\xE2\x80\x98", "'");
   ReplaceInvalidCharacters(ImprovedText, "\xE2\x80\x9C", "\"");
   ReplaceInvalidCharacters(ImprovedText, "\xE2\x80\x9D", "\"");
   ReplaceInvalidCharacters(ImprovedText, "\xE2\x80\x94", "--");
   return ImprovedText;
}

void TriffidStory::ReplaceInvalidCharacters(string& PageText, const string& Invalid, const string& Valid)
{
   size_t place = PageText.find(Invalid);
   while (place != string::npos)
   {
      PageText.replace(place, Invalid.size(), Valid);
      place = PageText.find(Invalid, place + Valid.size());
   }
}

string TriffidStory::GetPageText()
{
   try
   {
    string page; 
    ifstream bookFile("Gulliver'sTravelsBook.txt");
    if (!bookFile)
    {
      throw runtime_error("Could not open book file.");
    }
    else
    {
       for (int i = 1; i <= PageNumber; i++)
       {
        if (!getline(bookFile, page, '\f'))
        {
         throw out_of_range("Page does not exist.");
        }
       }
       return page;
      }
   }
   catch(exception &e)
   {
      cout << e.what() << endl;
      return "";
   }
   return "";
}

void TriffidStory::PageNavigation(bool direction)
{
   if (direction)
   {
      if (!CurrentNextPages.empty())
      {
         PreviousPages.push(CurrentNextPages.top());
         CurrentNextPages.pop();
      }
   }
   else
   {
      if (!PreviousPages.empty())
      {
         CurrentNextPages.push(PreviousPages.top());
         PreviousPages.pop();
      }
   }
   PageNumber = CurrentNextPages.top();
}

bool TriffidStory::isAbbreviation(const string& currentText)
{
   if (currentText.empty() || currentText[currentText.size() - 1] != '.')
   {
      return false;
   }
   else
   {
      for (size_t i = currentText.size() - 1; i > 0; i--)
      {
         if (currentText[i - 1] == ' ')
         {
           size_t letters = currentText.size() - 1 - i;
           if (letters <= 3 && letters >= 1 && currentText[i] >= 'A' && currentText[i] <= 'Z')
           {
             return true;
           }
           else
           {
             return false;
           } 
         }
      }
   }
   return false; 
}

void TriffidStory::AppendSentence(SentenceNode*& head, SentenceNode*& tail, const string& text)
{
    SentenceNode* node = new SentenceNode;
    node->text = text;
    node->next = nullptr;
    if (head == nullptr)
    {
        head = node;
        tail = node;
    }
    else
    {
        tail->next = node;
        tail = node;
    }
}

void TriffidStory::CreateSentences(const string& pageText)
{
    SentenceNode* tail = nullptr;
    for (size_t i = 0; i < pageText.size();)
    {
      if (i != 0 && i + 1 >= pageText.size())
      {
         break;
      }
      string current;
      for (size_t j = (i == 0) ? 0 : i + 1; j < pageText.size(); j++)
      {
        i = j + 1;
        char PageCharacter = pageText[j];
        if (PageCharacter == '\n')
        {
           PageCharacter = ' ';
        }
        current += PageCharacter;
        if ((PageCharacter == '.' || PageCharacter == '?' || PageCharacter == '!') && !isAbbreviation(current))
        {
            break;
        }
        i = j + 1;
      }
      if (!current.empty())
      {
         AppendSentence(SentenceHead, tail, current);
      }
   }
}

void TriffidStory::ReadStoryFile()
{
   for (int i = 283; i > 2; i--)
   {
      CurrentNextPages.push(i);
   }
   if (!CurrentNextPages.empty())
   {
      PageNumber = CurrentNextPages.top();
   }
   else
   {
      PageNumber = 3;
   }
}

bool TriffidStory::SearchPage(const string& PageText, MonsterType& Number)
{
   string words[5] = {"lilliput", "brobdingnag", "laput", "yahoo", "houyhnhnm"};
   for (int i = 0; i < 5; i++)
   {
      string word = words[i];
      for (size_t j = 0; j + word.size() <= PageText.size(); j++)
      {
         bool match = true;
         for (size_t k = 0; k < word.size(); k++)
         {
           if (PageText[j + k] == word[k])
           {
              continue;
           }
           else
           {
              match = false;
              break;
           }
         }
         if (match)
         {
            Number = MonsterAppears(i);
            return true;
         }
      }
   }
   return false;
}

MonsterType TriffidStory::MonsterAppears(int Number)
{
   switch (Number)
   {
     case 0: return LILLIPUTIAN;
     case 1: return BROBDINGNAGIAN;
     case 2: return LAPUTAN;
     case 3: return YAHOO;
     case 4: return HOUYHNHNM;
   }
   return LILLIPUTIAN;
}

int TriffidStory::RandomPlace(int size)
{
    if (size <= 0)
    { 
      return 0;
    }
    Counter++;
    int number = PageNumber * 37 + Counter * 17;
    number = (number * number + Counter * 31) % 10007;
    return number % size;
}

string TriffidStory::ConvertToLowercase(const string& Word)
{
   string Text = Word;
   for (int i = 0; i < Text.size(); i++)
   {
      if (Text[i] >= 'A' && Text[i] <= 'Z')
      {
         Text[i] = Text[i] + 32;
      }
   }
   return Text;
}

string TriffidStory::ConvertToUppercase(const string& Word)
{
   string Text = Word;
   if (Text[0] >= 'a' && Text[0] <= 'z')
   {
      Text[0] = Text[0] - 32;
   }
   return Text;
}

bool TriffidStory::CapitalCheck(const string& Word)
{
   string Text = Word;
   if (Text[0] >= 'A' && Text[0] <= 'Z')
   {
      return true;
   }
   return false;
}

bool TriffidStory::CheckForNonLetters(const string& word)
{
   for (int i = 0; i < word.size(); i++)
   {
      bool upper = word[i] >= 'A' && word[i] <= 'Z';
      bool lower = word[i] >= 'a' && word[i] <= 'z';
      if (!upper && !lower)
      {
         return false;
      }
   }
   return !word.empty();
}

string TriffidStory::CleanWord(const string& word)
{
   string lower = ConvertToLowercase(word);
   string result;
   for (int i = 0; i < lower.size(); i++)
   {
      if ((lower[i] >= 'a' && lower[i] <= 'z') || lower[i] == '\'')
      {
         result += lower[i];
      }
   }
   return result;
}

bool TriffidStory::ResolveWords(const string& word, WordType prev, WordType& type, const string& previousWord)
{
   if (previousWord == "to" && IsBaseVerb(word))
   {
      type = VERB;
      return true;
   }
   if (word == "work")
   {
      if (prev == PRONOUN)
      {
         type = VERB;
         return true;
      }
      if ((prev == ARTICLE || prev == ADJECTIVE))
      {
         type = NOUN;
         return true;
      }
      if (prev == PREPOSITION)
      {
         type = NOUN;
         return true;
      }
   }
   if (word == "that")
   {
      if ((prev == NOUN || prev == VERB || prev == ADJECTIVE))
         type = CONJUNCTION;
      else
         type = PRONOUN;

      return true;
   }
   if (word == "so" || word == "yet" || word == "as")
   {
      if (prev == NOUN || prev == VERB)
         type = CONJUNCTION;
      else
         type = ADVERB;

      return true;
   }
   if (word == "much")
   {
      if (prev == ARTICLE || prev == ADJECTIVE)
         type = ADJECTIVE;
      else
         type = ADVERB;

      return true;
   }
   if (word == "first" || word == "last")
   {
      if (prev == ARTICLE || prev == ADJECTIVE)
         type = ADJECTIVE;
      else
         type = ADVERB;

      return true;
   }
   return false;
}

bool TriffidStory::IsBaseVerb(const string& word)
{
   string verbs[] = {
      "be", "do", "have", "go", "come", "make",
      "take", "give", "get", "know", "think",
      "see", "find", "tell", "say", "want",
      "need", "work", "write", "read", "speak",
      "believe", "understand", "return", "appear",
      "seem", "become", "remain", "leave",
      "stand", "look", "feel", "hear", "run"
   };
   int size = sizeof(verbs) / sizeof(verbs[0]);
   for (int i = 0; i < size; i++)
   {
      if (word == verbs[i])
         return true;
   }
   return false;
}

bool TriffidStory::IsArticle(const string& word)
{
    string articles[3] = {"the", "a", "an"};
    for (int i = 0; i < 3; i++)
    {
      if (word == articles[i])
      {
         return true;
      }
    }
    return false;
}

bool TriffidStory::IsPreposition(const string& word)
{
   string prepositions[21] = {"in", "on", "at", "to", "of", "with", "from", "by", "for",
                              "into", "upon", "among", "about", "between", "against",
                              "under", "over", "through", "without", "within", "like"};
   for (int i = 0; i < 21; i++)
   {
      if (word == prepositions[i])
      {
         return true;
      }
   }
   return false;
}

bool TriffidStory::IsConjunction(const string& word)
{
   string conjunctions[20] = {"and", "but", "or", "nor", "yet", "so",
                              "although", "though", "because", "while",
                              "if", "that", "which", "whom", "whose", "than", 
                              "whether", "where", "who", "until"};
   for (int i = 0; i < 20; i++)
   {
      if (word == conjunctions[i])
      {
         return true;
      }
   }
   return false;
}

bool TriffidStory::IsPronoun(const string& word)
{
   string pronouns[13] = {"i", "he", "she", "it", "they", "we", "you", "my", "his", "her", "their", "me", "him"};
   for (int i = 0; i < 13; i++)
   {
      if (word == pronouns[i])
      {
         return true;
      }
   }
   return false;
}

bool TriffidStory::IsAuxiliary(const string& word)
{
   string auxiliaries[23] = {"is", "was", "were", "are", "be", "been", "had", "has", 
                             "have", "would", "should", "could", "will", "shall",
                             "does", "may", "did", "am", "being", "can", "might", 
                             "must", "ought"};
   for (int i = 0; i < 23; i++)
   {
      if (word == auxiliaries[i])
      {
         return true;
      }
   }
   return false;
}

bool TriffidStory::IsAdjective(const string& word)
{
   string adjectives[31] = {"good", "great", "small", "large", "true", "able",
                            "little", "own", "whole", "other", "same", "several",
                            "young", "old", "new", "first", "last", "many",
                            "kindred", "sacred", "cold", "old", "austrian", "bad", "violent", 
                            "extraordinary", "ancient", "some", "much", "convenient", "several"};
   for (int i = 0; i < 31; i++)
   {
      if (word == adjectives[i])
      {
         return true;
      }
   }
   int n = word.size();
   if (n >= 5)
   {
      string end3 = word.substr(n - 3);
      string end2 = word.substr(n - 2);
      if (end3 == "ous" || end3 == "ful" || end3 == "ble" ||
          end3 == "ive" || end3 == "ish")
      {
         return true;
      }
   }
   return false;
}

bool TriffidStory::IsAdverb(const string& word)
{
   string adverbs[26] = {"not", "very", "now", "then", "there", "here", "also",
                         "likewise", "only", "often", "never", "before", "too",
                         "still", "again", "ever", "together", "more", "less",
                        "therefore", "well", "almost", "quite", "perhaps",
                         "however", "indeed"};
   for (int i = 0; i < 26; i++)
   {
      if (word == adverbs[i])
      {
         return true;
      }
   }
   int n = word.size();
   if (n >= 4 && word[n - 2] == 'l' && word[n - 1] == 'y')
   {
      return true;
   }
   return false;
}

bool TriffidStory::IsVerb(const string& word, bool afterAuxiliary)
{
   string irregular[50] = {"drew", "found", "took", "came", "went", "saw", "made",
                        "said", "told", "knew", "gave", "got", "left", "kept",
                        "held", "felt", "thought", "brought", "began", "became",
                        "spoke", "wrote", "ran", "stood", "heard", "met", "sent",
                        "led", "fell", "grew", "do", "hold", "order", "remember", "strike",
                         "know", "done", "pretend", "dispute", "believe", "understand",
                         "convey", "agree", "speak", "draws", "finds", "takes", "comes",
                         "goes", "sees"};
   for (int i = 0; i < 50; i++)
   {
      if (word == irregular[i])
      {
        return true;
      }
   }
   if (afterAuxiliary && IsBaseVerb(word))
   {
      return true;
   }
   int size = word.size();
   if (size >= 4 && (word[size - 2] == 'e' && word[size - 1] == 'd' || word[size - 3] == 'i' && word[size - 2] == 'n' && word[size -1] == 'g'))
   {
      if (word == "hundred" || word == "morning" || word == "evening" || word == "king" || word == "thing")
      {
         return false;
      }
      return true;
   }
   else
   {
      return false;
   }
}

VerbForm TriffidStory::GetVerbForm(const string& word)
{
    int size = word.size();

    if (size >= 4 && word.substr(size - 3) == "ing")
    {
        return PRESENT_PARTICIPLE;
    }

    if (size >= 3 && word.substr(size - 2) == "ed")
    {
        return PAST_TENSE;
    }

    if (size >= 3 && word.substr(size - 1) == "s")
    {
        return THIRD_PERSON;
    }

    return BASE_FORM;
}

bool TriffidStory::IsVerbCompatible(
    const VerbCompatibility& verb,
    const string& previousWord)
{
    for (int i = 0; i < verb.pronounCount; i++)
    {
        if (verb.compatiblePronouns[i] == previousWord)
            return true;
    }
    for (int i = 0; i < verb.auxiliaryCount; i++)
    {
        if (verb.compatibleAuxiliaries[i] == previousWord)
            return true;
    }
    return false;
}

void TriffidStory::CategorizeWords(const string& PageText)
{
   CreateSentences(PageText);
   for (SentenceNode* p = SentenceHead; p != nullptr; p = p->next)
   {
      string word;
      for (int i = 0; i <= p->text.size(); i++)
      {
         if (i == p->text.size() || p->text[i] == ' ')
         {
            if (word != "")
            {
               WordCategories.push(word);
            }
            word = "";
         }
         else
         {
            word += p->text[i];
         }
      }
      WordType threeBack = ARTICLE;
      WordType twoBack = ARTICLE;
      WordType previousType = ARTICLE;
      int wordsSeen = 0;
      WordNode* previousNode = nullptr;
      FollowNode* pairEntry = nullptr;
      WordNode* contentNodes[40];
      int contentCount = 0;
      string previousWord;
      while (!WordCategories.empty())
      {
         string original = WordCategories.front();
         WordCategories.pop();
         string lowercase = CleanWord(original);
         if (lowercase == "")
         {
            continue;
         }
         bool AfterAuxiliary = (previousType == AUXILIARY);
         WordType type;
         if (ResolveWords(lowercase, previousType, type, previousWord)) {}
         else if (IsArticle(lowercase))            type = ARTICLE;
         else if (IsPreposition(lowercase))   type = PREPOSITION;
         else if (IsConjunction(lowercase))     type = CONJUNCTION;
         else if (IsPronoun(lowercase))     type = PRONOUN;
         else if (IsAuxiliary(lowercase))     type = AUXILIARY;
         else if (IsAdjective(lowercase))   type = ADJECTIVE;
         else if (IsAdverb(lowercase))   type = ADVERB;
         else if (IsVerb(lowercase, AfterAuxiliary)) type = VERB;
         else                               type = NOUN;
         WordNode* CurrentNode = InsertWord(type, lowercase);
         if ((type == NOUN || type == VERB || type == ADJECTIVE) &&
         lowercase.size() >= 4 && contentCount < 40)
         {
            contentNodes[contentCount] = CurrentNode;
            contentCount++;
         }
         if (previousNode != nullptr)
         {
           if (pairEntry != nullptr)
           {
              AddToList(pairEntry->followers, lowercase);
           }
           pairEntry = AddToList(previousNode->followers, lowercase);
         }
         previousNode = CurrentNode;
         if (type == NOUN && original.size() > 2 && CapitalCheck(original) && CheckForNonLetters(original))
         {
           AddCast(original);
         }
         if (wordsSeen >= 2)
         {
           WordTransitions[twoBack][previousType][type]++;
         }
         if (wordsSeen >= 3)
         {
            WordTransitions4[threeBack][twoBack][previousType][type]++;
         }
         threeBack = twoBack;
         twoBack = previousType;
         previousType = type;
         wordsSeen++;
         previousWord = lowercase;
      }
      for (int a = 0; a < contentCount; a++)
      {
         for (int b = a + 1; b < contentCount && b <= a + 4; b++)
         {
            AddToList(contentNodes[a]->related, contentNodes[b]->word);
            AddToList(contentNodes[b]->related, contentNodes[a]->word);
         }
      }
   }
   while (SentenceHead != nullptr)
   {
      SentenceNode* next = SentenceHead->next;
      delete SentenceHead;
      SentenceHead = next;
   }
}

WordNode* TriffidStory::InsertWord(WordType type, const string& word)
{
   WordNode* tail = nullptr;
   for (WordNode* p = Categories[type]; p != nullptr; p = p->next)
   {
      if (p->word == word)
      {
         p->count++;
         return p;
      }
      tail = p;
   }
   WordNode* node = new WordNode;
   node->word = word;
   node->count = 1;
   node->type = type;
   node->followers = nullptr;
   node->related = nullptr; 
   node->next = nullptr;
   if (tail == nullptr)
   {
      Categories[type] = node;
   }
   else
   {
      tail->next = node; 
   }
   return node;
}

FollowNode* TriffidStory::AddToList(FollowNode*& head, const string& word)
{
   FollowNode* tail = nullptr;
   for (FollowNode* f = head; f != nullptr; f = f->next)
   {
      if (f->word == word)
      {
         f->count++;
         return f;
      }
      tail = f;
   }
   FollowNode* created = new FollowNode;
   created->word = word;
   created->count = 1;
   created->followers = nullptr;
   created->next = nullptr;
   if (tail == nullptr)
      head = created;
   else
      tail->next = created;
   return created;
}

FollowNode* TriffidStory::FindFollower(FollowNode* head, const string& word)
{
   for (FollowNode* f = head; f != nullptr; f = f->next)
      if (f->word == word)
         return f;
   return nullptr;
}

string TriffidStory::PickFromList(FollowNode* head, WordType type, WordType previousType, const string& sentence)
{
   int total = 0;
   int activePronoun = 0;
   if (!sentence.empty())
   {
      string temp = sentence;
      if (temp[temp.size() - 1] == ' ')
      {
         temp = temp.substr(0, temp.size() - 1);
      }
      size_t sp = temp.rfind(' ');
      string lastWord;
      if (sp == string::npos)
      {
         lastWord = temp;
      }
      else
      {
         lastWord = temp.substr(sp + 1);
      }
      string lowerLast = ConvertToLowercase(lastWord);
      if (lowerLast == "you" || lowerLast == "we" || lowerLast == "they")
      {
         activePronoun = 1;
      }
      else if (lowerLast == "i")
      {
         activePronoun = 2;
      }
      else if (lowerLast == "he" || lowerLast == "she" || lowerLast == "it")
      {
         activePronoun = 3;
      }
   }

   for (FollowNode* f = head; f != nullptr; f = f->next)
   {
      int weight = f->count * 50;
      WordNode* node = FindWord(f->word, type);
      if (node == nullptr)
         continue;
      if (activePronoun == 1)
      {
         if (f->word == "is" || f->word == "was" || f->word == "has" || f->word == "does")
         {
            weight = 0;
         }
         else if (f->word == "are" || f->word == "were" || f->word == "have" || f->word == "do")
         {
            weight += 25;
         }
      }
      else if (activePronoun == 2)
      {
         if (f->word == "is" || f->word == "are" || f->word == "has" || f->word == "does")
         {
            weight = 0;
         }
         else if (f->word == "am" || f->word == "was" || f->word == "have" || f->word == "do")
         {
            weight += 25;
         }
      }
      else if (activePronoun == 3)
      {
         if (f->word == "are" || f->word == "were" || f->word == "have" || f->word == "do")
         {
            weight = 0;
         }
         else if (f->word == "is" || f->word == "was" || f->word == "has" || f->word == "does")
         {
            weight += 25;
         }
      }

      bool isSubordinate = (f->word == "that" || f->word == "which" || f->word == "while" ||
                      f->word == "when" || f->word == "as" || f->word == "after" ||
                      f->word == "because" || f->word == "although" || f->word == "though" ||
                      f->word == "if" || f->word == "whether" || f->word == "where" ||
                      f->word == "whose" || f->word == "whom");
      if (isSubordinate)
      {
         if (sentence.empty() || sentence.size() > 20)
         {
            weight = weight / 4;
         }
         else
         {
            weight = weight / 2;
         }
      }

      if (node != nullptr)
      {
         int relBonus = 0;
         for (FollowNode* r = node->related; r != nullptr; r = r->next)
         {
            if (r->word.size() > 3 &&
                (sentence.find(r->word) != string::npos || Topic.find(r->word) != string::npos))
            {
               relBonus += r->count;
            }
         }
         if (relBonus > 40)
         {
            relBonus = 40;
         }
         weight += relBonus;
      }

      if (f->word.size() > 4 && sentence.find(f->word) != string::npos)
      {
         weight += 10;
      }
      if (f->word.size() > 3 && Topic.find(f->word) != string::npos)
      {
         weight += 20;
      }

      if (weight < 0)
      {
         weight = 0;
      }
      total += weight;
   }

   if (total <= 0)
      return "";

   int r = RandomPlace(total);
   for (FollowNode* f = head; f != nullptr; f = f->next)
   {
      int weight = f->count * 50;
      WordNode* node = FindWord(f->word, type);
      if (node == nullptr)
          continue;
      if (activePronoun == 1)
      {
         if (f->word == "is" || f->word == "was" || f->word == "has" || f->word == "does")
         {
            weight = 0;
         }
         else if (f->word == "are" || f->word == "were" || f->word == "have" || f->word == "do")
         {
            weight += 25;
         }
      }
      else if (activePronoun == 2)
      {
         if (f->word == "is" || f->word == "are" || f->word == "has" || f->word == "does")
         {
            weight = 0;
         }
         else if (f->word == "am" || f->word == "was" || f->word == "have" || f->word == "do")
         {
            weight += 25;
         }
      }
      else if (activePronoun == 3)
      {
         if (f->word == "are" || f->word == "were" || f->word == "have" || f->word == "do")
         {
            weight = 0;
         }
         else if (f->word == "is" || f->word == "was" || f->word == "has" || f->word == "does")
         {
            weight += 25;
         }
      }

      bool isSubordinate = (f->word == "that" || f->word == "which" || f->word == "while" ||
                      f->word == "when" || f->word == "as" || f->word == "after" ||
                      f->word == "because" || f->word == "although" || f->word == "though" ||
                      f->word == "if" || f->word == "whether" || f->word == "where" ||
                      f->word == "whose" || f->word == "whom");
      if (isSubordinate)
      {
         if (sentence.empty() || sentence.size() > 20)
         {
            weight = weight / 4;
         }
         else
         {
            weight = weight / 2;
         }
      }

      if (node != nullptr)
      {
         int relBonus = 0;
         for (FollowNode* rel = node->related; rel != nullptr; rel = rel->next)
         {
            if (rel->word.size() > 3 &&
                (sentence.find(rel->word) != string::npos || Topic.find(rel->word) != string::npos))
            {
               relBonus += rel->count;
            }
         }
         if (relBonus > 40)
         {
            relBonus = 40;
         }
         weight += relBonus;
      }

      if (f->word.size() > 4 && sentence.find(f->word) != string::npos)
      {
         weight += 10;
      }
      if (f->word.size() > 3 && Topic.find(f->word) != string::npos)
      {
         weight += 20;
      }

      if (weight > 0)
      {
         r = r - weight;
         if (r < 0)
            return f->word;
      }
   }
   return "";
}

void TriffidStory::FreeFollowers(FollowNode* head)
{
   while (head != nullptr)
   {
      FollowNode* next = head->next;
      FreeFollowers(head->followers);
      delete head;
      head = next;
   }
}

WordNode* TriffidStory::FindWord(const string& word, WordType type)
{
   for (WordNode* p = Categories[type]; p != nullptr; p = p->next)
   {
      if (p->word == word)
         return p;
   }
   return nullptr;
}

void TriffidStory::AddCast(const string& name)
{
   for (int i = 0; i < CastSize; i++)
   {
      if (Cast[i].GetName() == name)
      {
         return;
      }
   }
   if (CastSize == CastCapacity)
   {
      Triffid* bigger = new Triffid[CastCapacity * 2];
      for (int i = 0; i < CastSize; i++)
      {
         bigger[i] = Cast[i];
      }
      delete[] Cast;
      Cast = bigger;
      CastCapacity = CastCapacity * 2;
   }
   Cast[CastSize] = Triffid(name);
   CastSize++;
}

void TriffidStory::SortCast()
{
   for (int i = 0; i < CastSize - 1; i++)
   {
      for (int j = 0; j < CastSize - 1 - i; j++)
      {
         if (Cast[j + 1] ^ Cast[j])
         {
            Triffid temp = Cast[j];
            Cast[j] = Cast[j + 1];
            Cast[j + 1] = temp;
         }
      }
   }
}

void TriffidStory::PrintCast()
{
   for (int i = 0; i < CastSize; i++)
   {
     if (Cast[i].GetName() != "Bull" && Cast[i].GetName() != "Austrian" && Cast[i].GetName() != "Year")
     {
        cout << Cast[i].GetName() << endl;
     }
   }
}

string TriffidStory::FirstWord(const string& sentence)
{
   string first;
   for (int i = 0; i < sentence.size() && sentence[i] != ' '; i++)
   {
      first += sentence[i];
   }
   return ConvertToLowercase(first);
}

bool TriffidStory::InvalidStart(const string& word)
{
   string banned[26] = {"me", "him", "her", "them", "us", "its", "than", 
                       "that", "which", "while", "when", "as", "after", "because",
                       "although", "though", "if", "whether", "who", "whose", "whom",
                       "wherein", "against", "of", "about" "kind"};
   for (int i = 0; i < 26; i++)
   {
      if (word == banned[i])
      {
         return true;
      }
   }
   return false;
}

int TriffidStory::WeightedPick(const int weights[], int size, int total)
{
   int r = RandomPlace(total);
   for (int i = 0; i < size; i++)
   {
      r = r - weights[i];
      if (r < 0)
      {
         return i;
      }
   }
   return size - 1;
}

WordType TriffidStory::NextCategory(WordType current,
                                    WordType previous,
                                    WordType older)
{
   int weights[9] = {0};
   int total = 0;
   for (int i = 0; i < 9; i++)
   {
      weights[i] = WordTransitions4[older][previous][current][i];
      total += weights[i];
   }
   if (total == 0)
   {
      for (int i = 0; i < 9; i++)
      {
         weights[i] = WordTransitions[previous][current][i];
         total += weights[i];
      }
   }
   if (total == 0)
   {
      for (int a = 0; a < 9; a++)
      {
         for (int i = 0; i < 9; i++)
         {
            weights[i] += WordTransitions[a][current][i];
         }
      }
      for (int i = 0; i < 9; i++)
      {
         total += weights[i];
      }
   }
   if (total == 0)
   {
      return NOUN;
   }
   return static_cast<WordType>(
      WeightedPick(weights, 9, total));
}

string TriffidStory::PickWord(WordType type, WordNode* previous)
{
   int total = 0;
   for (WordNode* p = Categories[type]; p != nullptr; p = p->next)
   {
      int weight = p->count;
      if (previous != nullptr)
      {
         for (FollowNode* f = previous->followers; f != nullptr; f = f->next)
         {
            if (f->word == p->word)
            {
               weight += f->count * 10;
               break;
            }
         }
      }
      total += weight;
   }
   if (total == 0)
   {
      return "";
   }
   int r = RandomPlace(total);
   for (WordNode* p = Categories[type]; p != nullptr; p = p->next)
   {
      int weight = p->count;
      if (previous != nullptr)
      {
         for (FollowNode* f = previous->followers; f != nullptr; f = f->next)
         {
            if (f->word == p->word)
            {
               weight += f->count * 10;
               break;
            }
         }
      }
      if (p->word.size() > 3 && Topic.find(p->word) != string::npos)
      {
         weight += p->count * 3 + 4;
      }
      for (FollowNode* rel = p->related; rel != nullptr; rel = rel->next)
      {
         if (rel->word.size() > 3 && Topic.find(rel->word) != string::npos)
         {
            weight += rel->count * 2;
         }
      }
      r = r - weight;
      if (r < 0)
      {
         return p->word;
      }
   }
   return "";
}

string TriffidStory::GenerateSentence()
{
   string sentence;
   int RandomType = RandomPlace(3);
   WordType type;
   WordType lastType = ARTICLE;
   WordType twoBack = ARTICLE;
   WordType threeBack = ARTICLE;
   if (RandomType == 1)
   {
      type = ARTICLE;
   }
   else if (RandomType == 2)
   {
      type = PRONOUN;
   }
   else
   {
      type = NOUN;
   }
   int SentenceLength = RandomPlace(8) + 4;
   WordNode* current = nullptr;
   bool hasVerb = false;
   bool hasMainClauseVerb = false;
   int wordCount = 0;
   int verbCount = 0;
   bool sawSubordinator = false;
   int verbsAfterSubordinator = 0;
   FollowNode* pairEntry = nullptr;
   for (int i = 0; i < 25; i++)
   {
      string word;
      if (pairEntry != nullptr && pairEntry->followers != nullptr)
      {
         word = PickFromList(pairEntry->followers, type, lastType, sentence);
      }
      if (word == "" && current != nullptr && current->followers != nullptr)
      {
         word = PickFromList(current->followers, type, lastType, sentence);
      }
      if (word == "")
      {
         word = PickWord(type, current);
      }
      if (word == "")
      {
         break;
      }
      if (current != nullptr)
      {
         pairEntry = FindFollower(current->followers, word);
      }
      else
      {
         pairEntry = nullptr;
      }
      current = FindWord(word, type);
      WordType actualType = type;
      if (current != nullptr)
      {
         actualType = current->type;
      }
      threeBack = twoBack;
      twoBack = lastType;
      lastType = actualType;
      if (actualType == VERB || actualType == AUXILIARY)
      {
         hasVerb = true;
         verbCount++;
         if (sawSubordinator)
         {
            verbsAfterSubordinator++;
         }
         else
         {
            hasMainClauseVerb = true;
         }
      }
      if (i == 0)
      {
         word = ConvertToUppercase(word);
      }
      if (word == "i")
      {
         word = ConvertToUppercase(word);
      }
      string lowerWord = ConvertToLowercase(word);
      if (lowerWord == "that" || lowerWord == "which" || lowerWord == "who" ||
          lowerWord == "whom" || lowerWord == "whose" || lowerWord == "when" ||
          lowerWord == "where" || lowerWord == "because" || lowerWord == "although" ||
          lowerWord == "though" || lowerWord == "if" || lowerWord == "whether")
      {
         sawSubordinator = true;
         verbsAfterSubordinator = 0;
      }
      bool isNewSubordinator = (lowerWord == "that" || lowerWord == "which" || lowerWord == "who" ||
                          lowerWord == "whom" || lowerWord == "whose" || lowerWord == "when" ||
                          lowerWord == "where" || lowerWord == "because" || lowerWord == "although" ||
                          lowerWord == "though" || lowerWord == "if" || lowerWord == "whether");
      if (isNewSubordinator)
      {
         sawSubordinator = true;
         verbsAfterSubordinator = 0;
      }
      for (int k = 0; k < CastSize; k++)
      {
         if (ConvertToLowercase(Cast[k].GetName()) == lowerWord)
         {
            word = Cast[k].GetName();
            break;
         }
      }
      if (lowerWord == "gulliver" || lowerWord == "caesar")
      {
         word = ConvertToUppercase(word);
      }
      if (i >= 6 && (lowerWord == "and" || lowerWord == "or" || lowerWord == "but"))
      {
         if (sentence.size() > 0 && sentence[sentence.size() - 1] == ' ')
         {
            string withoutSpace = sentence.substr(0, sentence.size() - 1);
            if (withoutSpace.size() > 0 && withoutSpace[withoutSpace.size() - 1] != ',')
            {
               sentence = withoutSpace + ", ";
            }
         }
      }
      sentence += word;
      sentence += " ";
      wordCount++;
      bool endsWithIng = (word.size() >= 4 && word[word.size() - 3] == 'i' &&
                          word[word.size() - 2] == 'n' && word[word.size() - 1] == 'g');
      bool endsWithPossessive = (word.size() >= 3 && word[word.size() - 2] == '\'' &&
                                 word[word.size() - 1] == 's');
      bool canEnd = (actualType == NOUN && twoBack != NOUN && !sawSubordinator && !endsWithIng && !endsWithPossessive);
      if (i >= SentenceLength && canEnd && hasVerb)
      {
         break;
      }
      type = NextCategory(lastType, twoBack, threeBack);
   }
   if (sentence.size() > 0 && sentence[sentence.size() - 1] == ' ')
   {
      sentence = sentence.substr(0, sentence.size() - 1);
   }
   size_t andPos = sentence.rfind(" and ");
   if (andPos != string::npos && andPos > 10)
   {
      string afterAnd = sentence.substr(andPos + 5);
      if (afterAnd.find("ing ") != string::npos || afterAnd.find("my ") == 0)
      {
         sentence = sentence.substr(0, andPos);
      }
   }
   bool trimming = true;
   while (trimming && !sentence.empty())
   {
      size_t lastSpace = sentence.rfind(' ');
      string lastWord;
      if (lastSpace == string::npos)
      {
         lastWord = sentence;
      }
      else
      {
         lastWord = sentence.substr(lastSpace + 1);
      }
      if (lastWord.size() > 0 && lastWord[lastWord.size() - 1] == ',')
      {
         lastWord = lastWord.substr(0, lastWord.size() - 1);
      }
      string lowerLast = ConvertToLowercase(lastWord);
      if (lowerLast == "and" || lowerLast == "or" || lowerLast == "but" ||
          lowerLast == "nor" || lowerLast == "yet" || lowerLast == "so" ||
          lowerLast == "of" || lowerLast == "to" || lowerLast == "with" ||
          lowerLast == "in" || lowerLast == "at" || lowerLast == "on" ||
          lowerLast == "for" || lowerLast == "from" || lowerLast == "by" ||
          lowerLast == "into" || lowerLast == "upon" || lowerLast == "among" ||
          lowerLast == "about" || lowerLast == "between" || lowerLast == "against" ||
          lowerLast == "under" || lowerLast == "over" || lowerLast == "through" ||
          lowerLast == "without" || lowerLast == "within" || lowerLast == "like" ||
          lowerLast == "near" || lowerLast == "as" || lowerLast == "after" ||
          lowerLast == "before" || lowerLast == "until" || lowerLast == "while" ||
          lowerLast == "when" || lowerLast == "because" || lowerLast == "although" ||
          lowerLast == "though" || lowerLast == "if" || lowerLast == "whether" ||
          lowerLast == "than" || lowerLast == "the" || lowerLast == "a" ||
          lowerLast == "an" || lowerLast == "my" || lowerLast == "his" ||
          lowerLast == "her" || lowerLast == "its" || lowerLast == "their" ||
          lowerLast == "who" || lowerLast == "whom" || lowerLast == "which" ||
          lowerLast == "that" || lowerLast == "where" || lowerLast == "whose" ||
          lowerLast == "much")
      {
         if (lastSpace == string::npos)
         {
            sentence = "";
            trimming = false;
         }
         else
         {
            sentence = sentence.substr(0, lastSpace);
         }
      }
      else
      {
         trimming = false;
      }
   }
   if (sentence.size() > 0 && sentence[sentence.size() - 1] == ',')
   {
      sentence = sentence.substr(0, sentence.size() - 1);
   }
   if (sentence.size() > 0 && sentence[sentence.size() - 1] != '.')
   {
      sentence = sentence + ".";
   }
   bool stillHasVerb = false;
   int remainingWords = 0;
   string scanWord;
   for (size_t idx = 0; idx <= sentence.size(); idx++)
   {
      if (idx == sentence.size() || sentence[idx] == ' ' || sentence[idx] == '.')
      {
         if (!scanWord.empty())
         {
            remainingWords++;
            string cleaned = CleanWord(scanWord);
            WordNode* foundVerb = FindWord(cleaned, VERB);
            WordNode* foundAuxiliary = FindWord(cleaned, AUXILIARY);
            if (foundVerb != nullptr || foundAuxiliary != nullptr)
            {
               stillHasVerb = true;
            }
            scanWord = "";
         }
      }
      else
      {
         scanWord += sentence[idx];
      }
   }
   string first = FirstWord(sentence);
   if ((!stillHasVerb || !hasMainClauseVerb || remainingWords < 4) && StartTries < 100)
   {
      StartTries++;
      return GenerateSentence();
   }
   else if (remainingWords >= 14 && verbCount < 2 && StartTries < 100)
   {
      StartTries++;
      return GenerateSentence();
   }
   else if (sentence != "" && (InvalidStart(first) || first == "id") && StartTries < 100)
   {
      StartTries++;
      return GenerateSentence();
   }
   else
   {
      StartTries = 0;
      return sentence;
   }
}

void TriffidStory::GenerateOptions(string options[])
{
   for (int i = 0; i < 4; i++)
   {
      string candidate = GenerateSentence();
      int tries = 0;
      for (int j = 0; j < i && tries < 5; j++)
      {
         if (candidate == options[j])
         {
            candidate = GenerateSentence();
            tries++;
            j = -1;
         }
      }
      options[i] = candidate;
   }
   PrintOptions(options);
}

void TriffidStory::PrintOptions(const string options[])
{
   char letter = 'A';
   for (int i = 0; i < 4; i++)
   {
      cout << letter << ") " << options[i] << endl;
      letter++;
   }
}