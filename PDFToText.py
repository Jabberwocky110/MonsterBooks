#File Name: PDFToText.py
#Programmer: Ivy Slusser
#Course: CSC1720 Section 1
#Date: November 29, 2026
#Path: /home/students/islusser/CSC1720/slusserDragonDrop.cpp
#Description: This program converts a pdf to a txt file for input into the program.
#Help received: N/A

# Library to convert the pdf
from pypdf import PdfReader

#Path to the PDF
reader = PdfReader("C:/Users/ivysl/MonsterBooks/Gulliver's_Travels-Jonathan_Swift.pdf")

# One page of text per chunk, separated by a form-feed
with open("book.txt", "w", encoding="utf-8") as out:
    for page in reader.pages:
        out.write(page.extract_text() + "\f")

