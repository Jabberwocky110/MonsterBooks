from pypdf import PdfReader

reader = PdfReader("C:/Users/ivysl/MonsterBooks/Gulliver's_Travels-Jonathan_Swift.pdf")

# One page of text per chunk, separated by a form-feed
with open("book.txt", "w", encoding="utf-8") as out:
    for page in reader.pages:
        out.write(page.extract_text() + "\f")

print("Pages:", len(reader.pages))