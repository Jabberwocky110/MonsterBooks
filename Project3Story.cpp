#include "Project3Story.h"
#include <iostream>
#include <stack>
#include <fstream>
#include <stdexcept>
#include <sstream>

void TriffidStory::ReadStoryFile()
{
   for (int i = 279; i > 6; i--)
   {
      CurrentNextPages.push(i);
   }
}

string TriffidStory::ReadPage()
{
   ReadStoryFile(); 
   int pageNumber = CurrentNextPages.top();
    ifstream file("C:/Users/ivysl/MonsterBooks/Gulliver's_Travels-Jonathan_Swift.pdf", ios::binary);
    string Data;
    char FileCharacter;
    try
    {
      if (!file)
      {
         throw runtime_error("File not found");
      }
      else
      {
       while(file.get(FileCharacter))
       {
         Data += FileCharacter;
       }
       file.close();
       int ContentObject = 77;
       int UnicodeObject = 842;
       size_t objectPosition = Data.find(
        to_string(ContentObject) + " 0 obj"
       );
       size_t streamPosition = Data.find("stream", objectPosition);
       size_t dataPosition = streamPosition + 6;
       if (Data[dataPosition] == '\r') dataPosition++;
       if (Data[dataPosition] == '\n') dataPosition++;
       string compressedData = Data.substr(dataPosition, 1990);
       unsigned char deflateByte =
       static_cast<unsigned char>(compressedData[2]);
       size_t bitPosition = 0;
       auto ReadBit = [&]() -> int
       {
          int bit = (static_cast<unsigned char>(
          compressedData[2 + bitPosition / 8])
          >> (bitPosition % 8)) & 1;
          bitPosition++;
          return bit;
       };
       auto ReadBits = [&](int count) -> int
       {
          int value = 0;
          for (int i = 0; i < count; i++)
          {
             value |= (ReadBit() << i);
          }
          return value;
       };
       int BFINAL = ReadBits(1);
       int BTYPE = ReadBits(2);
       if (BFINAL != 1 || BTYPE != 2)
       {
         throw runtime_error("Unexpected DEFLATE block");
       }
       int HLIT = ReadBits(5) + 257;
       int HDIST = ReadBits(5) + 1;
       int HCLEN = ReadBits(4) + 4;
       int CodeLengthOrder[19] =
       {
         16, 17, 18, 0, 8, 7, 9, 6, 10, 5,
         11, 4, 12, 3, 13, 2, 14, 1, 15
       };
       int CodeLengthTable[19] = {0};
       for (int i = 0; i < HCLEN; i++)
       {
          CodeLengthTable[CodeLengthOrder[i]] = ReadBits(3);
       }
       int CodeCounts[16] = {0};
       int NextCode[16] = {0};
       for (int i = 0; i < 19; i++)
       {
          if (CodeLengthTable[i] > 0)
          {
            CodeCounts[CodeLengthTable[i]]++;
          }
       }
      int Code = 0;
      for (int Bits = 1; Bits <= 15; Bits++)
      {
         Code = (Code + CodeCounts[Bits - 1]) << 1;
         NextCode[Bits] = Code;
      }
      int HuffmanCodes[19] = {0};
      for (int i = 0; i < 19; i++)
      {
         int Length = CodeLengthTable[i];
         if (Length > 0)
         {
            HuffmanCodes[i] = NextCode[Length];
            NextCode[Length]++;
         }
      }
      auto DecodeCodeLength = [&]() -> int
      {
        int Code = 0;
        for (int Length = 1; Length <= 15; Length++)
        {
           Code = (Code << 1) | ReadBit();
           for (int Symbol = 0; Symbol < 19; Symbol++)
           {
            if (CodeLengthTable[Symbol] == Length &&
                HuffmanCodes[Symbol] == Code)
            {
                return Symbol;
            }
          }
       }
       return -1;
      };
      int AllCodeLengths[305] = {0};
      int TotalLengths = HLIT + HDIST;
      for (int i = 0; i < TotalLengths; )
      {
         int Symbol = DecodeCodeLength();
         if (Symbol >= 0 && Symbol <= 15)
         {
           AllCodeLengths[i] = Symbol;
           i++;
        }
        else if (Symbol == 16)
        {
           int Repeat = ReadBits(2) + 3;
           int PreviousLength = AllCodeLengths[i - 1];
           for (int j = 0; j < Repeat; j++)
           {
              AllCodeLengths[i] = PreviousLength;
              i++;
           }
        }
        else if (Symbol == 17)
        {
           int Repeat = ReadBits(3) + 3;
           for (int j = 0; j < Repeat; j++)
           {
              AllCodeLengths[i] = 0;
              i++;
           }
        }
        else if (Symbol == 18)
        {
           int Repeat = ReadBits(7) + 11;
           for (int j = 0; j < Repeat; j++)
           {
              AllCodeLengths[i] = 0;
              i++;
           }
        }
     }
     auto BuildHuffmanCodes = [&](int Lengths[], int Codes[], int Count)
     {
       int CodeCounts[16] = {0};
       int NextCode[16] = {0};
       for (int i = 0; i < Count; i++)
       {
          if (Lengths[i] > 0)
          {
            CodeCounts[Lengths[i]]++;
          }
       }
       int Code = 0;
       for (int Bits = 1; Bits <= 15; Bits++)
       {
          Code = (Code + CodeCounts[Bits - 1]) << 1;
          NextCode[Bits] = Code;
       }
       for (int i = 0; i < Count; i++)
       {
          int Length = Lengths[i];
          if (Length > 0)
          {
              Codes[i] = NextCode[Length]++;
          }
       }
   };
   int LiteralCodes[286] = {0};
   int DistanceCodes[32] = {0};
   BuildHuffmanCodes(AllCodeLengths, LiteralCodes, HLIT);
   BuildHuffmanCodes(
    AllCodeLengths + HLIT,
    DistanceCodes,
    HDIST
   );
   auto DecodeHuffman = [&](int Lengths[], int Codes[], int Count) -> int
   {
      int Code = 0;
      for (int Length = 1; Length <= 15; Length++)
      {
        Code = (Code << 1) | ReadBit();
        for (int Symbol = 0; Symbol < Count; Symbol++)
        {
            if (Lengths[Symbol] == Length &&
                Codes[Symbol] == Code)
            {
                return Symbol;
            }
        }
      }
      return -1;
   };
   int LengthBase[29] =
   {
    3, 4, 5, 6, 7, 8, 9, 10,
    11, 13, 15, 17, 19, 23, 27, 31,
    35, 43, 51, 59, 67, 83, 99, 115,
    131, 163, 195, 227, 258
   };
   int LengthExtra[29] =
   {
    0, 0, 0, 0, 0, 0, 0, 0,
    1, 1, 1, 1, 2, 2, 2, 2,
    3, 3, 3, 3, 4, 4, 4, 4,
    5, 5, 5, 5, 0
   };
   int DistanceBase[30] =
   {
    1, 2, 3, 4, 5, 7, 9, 13,
    17, 25, 33, 49, 65, 97, 129, 193,
    257, 385, 513, 769, 1025, 1537, 2049,
    3073, 4097, 6145, 8193, 12289,
    16385, 24577
   };
   int DistanceExtra[30] =
   {
    0, 0, 0, 0, 1, 1, 2, 2,
    3, 3, 4, 4, 5, 5, 6, 6,
    7, 7, 8, 8, 9, 9, 10, 10,
    11, 11, 12, 12, 13, 13
   };
   string DecompressedData = "";
   while (true)
   {
      int Symbol = DecodeHuffman(
         AllCodeLengths, LiteralCodes, HLIT);
      if (Symbol >= 0 && Symbol <= 255)
      {
        DecompressedData += static_cast<char>(Symbol);
      }
      else if (Symbol == 256)
      {
        break;
      }
      else if (Symbol >= 257 && Symbol <= 285)
      {
        int Index = Symbol - 257;
        int Length = LengthBase[Index]
                   + ReadBits(LengthExtra[Index]);
        int DistanceSymbol = DecodeHuffman(
            AllCodeLengths + HLIT,
            DistanceCodes,
            HDIST);
        if (DistanceSymbol < 0 || DistanceSymbol >= 30)
        {
            cout << "Invalid distance symbol" << endl;
            break;
        }
        int Distance = DistanceBase[DistanceSymbol]
                     + ReadBits(DistanceExtra[DistanceSymbol]);
        if (Distance > DecompressedData.size())
        {
            cout << "Invalid distance" << endl;
            break;
        }
        for (int i = 0; i < Length; i++)
        {
            DecompressedData +=
                DecompressedData[DecompressedData.size() - Distance];
        }
      }
      else
      {
        cout << "Invalid Huffman symbol: " << Symbol << endl;
        break;
      }
   }
   cout << "DECOMPRESSED SIZE: "
     << DecompressedData.size() << endl;
   cout << DecompressedData << endl;
   size_t unicodePosition = Data.find(
    to_string(UnicodeObject) + " 0 obj"
   );
   if (unicodePosition == string::npos)
   {
     throw runtime_error("ToUnicode object not found");
   }
   size_t unicodeEnd = Data.find("endobj", unicodePosition);
   cout << Data.substr(
    unicodePosition,
    unicodeEnd - unicodePosition
   ) << endl;
   size_t unicodeObject = Data.find("842 0 obj");
   size_t unicodeStream = Data.find("stream", unicodeObject);
   size_t unicodeData = unicodeStream + 6;
   if (Data[unicodeData] == '\r')
    unicodeData++;
   if (Data[unicodeData] == '\n')
    unicodeData++;
   string unicodeCompressed = Data.substr(unicodeData, 704);
   string CMapData;
   compressedData = unicodeCompressed;
   cout << "Unicode stream size: "
     << unicodeCompressed.size() << endl;
   cout << "First byte: "
     << static_cast<int>(
         static_cast<unsigned char>(unicodeCompressed[0]))
     << endl;
   cout << "Byte 2: "
     << static_cast<int>(
         static_cast<unsigned char>(unicodeCompressed[1]))
     << endl;
   cout << "Byte 3: "
     << static_cast<int>(
         static_cast<unsigned char>(unicodeCompressed[2]))
     << endl;
   cout << "BFINAL: " << BFINAL << endl;
   cout << "BTYPE: " << BTYPE << endl;
   cout << "HLIT: " << HLIT << endl;
   cout << "HDIST: " << HDIST << endl;
   cout << "HCLEN: " << HCLEN << endl;
   cout << "DECOMPRESSED SIZE: " << DecompressedData.size() << endl;
   cout << DecompressedData << endl;
   int UnicodeMap[65536];

for (int i = 0; i < 65536; i++)
{
    UnicodeMap[i] = -1;
}
CMapData = DecompressedData;
string line;

bool InBFChar = false;
bool InBFRange = false;
istringstream CMapStream(CMapData);
while (getline(CMapStream, line))
{
    if (line.find("beginbfchar") != string::npos)
    {
        InBFChar = true;
        continue;
    }

    if (line.find("endbfchar") != string::npos)
    {
        InBFChar = false;
        continue;
    }

    if (line.find("beginbfrange") != string::npos)
    {
        InBFRange = true;
        continue;
    }

    if (line.find("endbfrange") != string::npos)
    {
        InBFRange = false;
        continue;
    }

    istringstream LineStream(line);

    string First, Second, Third;

    if (InBFChar)
    {
        if (LineStream >> First >> Second)
        {
            int Source = stoi(First.substr(1, 4), nullptr, 16);
            int Destination = stoi(Second.substr(1, 4), nullptr, 16);

            UnicodeMap[Source] = Destination;
        }
    }

    else if (InBFRange)
    {
        if (LineStream >> First >> Second >> Third)
        {
            int Start = stoi(First.substr(1, 4), nullptr, 16);
            int End = stoi(Second.substr(1, 4), nullptr, 16);
            int Destination = stoi(Third.substr(1, 4), nullptr, 16);

            for (int i = Start; i <= End; i++)
            {
                UnicodeMap[i] = Destination + (i - Start);
            }
        }
    }
    cout << (char)UnicodeMap[0x002C];
cout << (char)UnicodeMap[0x0003];
cout << (char)UnicodeMap[0x004B];
cout << (char)UnicodeMap[0x0052];
cout << (char)UnicodeMap[0x0053];
cout << (char)UnicodeMap[0x0048] << endl;
string PageText = "";
size_t Position = DecompressedData.find(
    "<002C0003004B005200530048"
);

if (Position != string::npos)
{
    size_t End = DecompressedData.find('>', Position);

    string HexText = DecompressedData.substr(
        Position + 1,
        End - Position - 1
    );

    for (size_t i = 0; i + 3 < HexText.length(); i += 4)
    {
        int CharacterCode = stoi(HexText.substr(i, 4), nullptr, 16);

        cout << UnicodeMap[CharacterCode] << " ";
    }
}
for (size_t i = 0; i < DecompressedData.length(); i++)
{
    if (DecompressedData.compare(i, 2, "BT") == 0)
    {
        size_t End = DecompressedData.find("ET", i);

        if (End == string::npos)
        {
            break;
        }

        string TextBlock = DecompressedData.substr(i, End - i);
        if (TextBlock.find("/F5") == string::npos)
        {
          i = End + 1;
          continue;
        }
        size_t Start = TextBlock.find('<');

while (Start != string::npos)
{
    size_t EndHex = TextBlock.find('>', Start);

    if (EndHex == string::npos)
    {
        break;
    }

    for (size_t k = Start + 1; k + 3 < EndHex; k += 4)
    {
        string HexCode = TextBlock.substr(k, 4);
        int CharacterCode = stoi(HexCode, nullptr, 16);

        if (UnicodeMap[CharacterCode] > 0)
        {
            PageText += (char)UnicodeMap[CharacterCode];
        }
    }

    Start = TextBlock.find('<', EndHex + 1);
}

PageText += "\n";
    cout << PageText << endl;
    }

}
cout << "002C mapping: " << UnicodeMap[0x002C] << endl;
}
   } 
    }
    catch(const exception& e)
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
      PreviousPages.push(CurrentNextPages.top());
      CurrentNextPages.pop();
   }
   else
   {
      CurrentNextPages.push(PreviousPages.top());
      PreviousPages.pop();
   }
}

