# MonsterBooks
### An Experimental C++ Interactive Story & Statistical Text-Generation Engine

MonsterBooks is an interactive literary experiment built in C++ that transforms *Gulliver's Travels* by Jonathan Swift into a procedurally generated story experience.

Rather than relying on an external AI service, API, or natural-language-processing library, MonsterBooks implements its own statistical text-generation mechanisms. It analyzes the source text, categorizes vocabulary by grammatical type, tracks word-transition patterns, and uses weighted probability to generate new sentences.

The result is an interactive experience where the reader's choices become additional data that influences subsequent text generation.

**Built independently in C++ as a project for CSC 1720.**

---

## Features

### Statistical Text Generation
- Custom four-gram grammatical-category transition model.
- Word-level transition tracking using linked lists.
- Statistical word selection based on observed frequencies.
- Weighted probability selection.
- Backoff mechanisms when longer transition patterns are unavailable.
- Sentence construction with grammatical checks and filtering.

### Interactive Story System
- Uses *Gulliver's Travels* as its source text.
- Generates new sentences rather than simply displaying passages from the book.
- Presents multiple generated story choices.
- Incorporates player choices into the generation system.
- Gives recent choices additional influence through recency-based weighting.
- Uses page proximity and story topics to influence word selection.

### Monster System
- Recognizes monsters and characters appearing in the story.
- Tracks monster encounters.
- Includes monster-related interactions within the generated story.
- Sorts the story's cast alphabetically using an overloaded operator.

### Data Structures & C++ Concepts
- Classes and object composition.
- Enumerated data types.
- Linked lists and nested linked structures.
- Stacks for forward and backward page navigation.
- Queues.
- Multidimensional arrays for grammatical transition tracking.
- Operator overloading.
- File input/output and persistent user progress.
- Exception handling and input validation.

---

## How It Works

MonsterBooks processes the source text and builds statistical information about its vocabulary and word relationships.

### 1. Text Processing

The source text is read and cleaned before being divided into sentences and individual words.

Words are categorized into ten grammatical types:

- Articles
- Determiners
- Prepositions
- Conjunctions
- Pronouns
- Auxiliary verbs
- Adjectives
- Adverbs
- Verbs
- Nouns

### 2. Transition Modeling

The program tracks relationships between words and their grammatical categories.

It maintains word-level follower structures and multidimensional arrays that record grammatical-category transitions.

The four-gram model considers sequences of four grammatical categories when estimating what category may follow.

When a longer transition pattern has insufficient data, the category-selection logic can fall back to shorter patterns.

### 3. Weighted Word Selection

Words are selected using statistical weights rather than a fixed collection of sentence templates.

The weighting system considers factors including:

- Original word frequency.
- Frequency of word transitions.
- Player-generated vocabulary and choices.
- Recency of player choices.
- Proximity to the current book page.
- Relevance to the current story topic.

This allows the generated text to reflect both the original source material and the reader's decisions.

### 4. Interactive Adaptation

The reader receives generated story options and selects how the story should proceed.

Those selections are saved to a progress file and processed as additional input for the statistical model.

Consequently, the reader's previous choices can influence future word selection.

---

## Technology

| Component | Implementation |
|---|---|
| Language | C++ |
| Text generation | Custom statistical model |
| Language modeling | Four-gram grammatical transitions and word-level transitions |
| Data structures | Linked lists, stacks, queues, arrays |
| Persistence | File input/output |
| External AI APIs | None |
| External NLP/ML libraries | None |

The C++ application uses standard-library facilities and implements its own text-generation structures and selection logic.

---

## Getting Started

### Requirements

- A C++ compiler supporting the project's C++ features.
- `g++` recommended.

### Compile

From the project directory:

```bash
g++ Project3Story.cpp Project3.cpp test.cpp -o MonsterBooks
```

### Run

On Linux or macOS:

```bash
./MonsterBooks
```

On Windows:

```bash
MonsterBooks.exe
```

Make sure the required text and progress files are available in the working directory.

---

## Project Structure

| File | Description |
|---|---|
| `Project3.cpp` | Monster class implementation and progress-file operations |
| `Project3.h` | Monster class and monster-type enumeration |
| `Project3Story.cpp` | Story processing, statistical modeling, and generation |
| `Project3Story.h` | Story class, word structures, and transition definitions |
| `test.cpp` | Program entry point |
| `Gulliver'sTravelsBook.txt` | Processed source text |
| `Gulliver's_Travels-Jonathan_Swift.pdf` | Source book |
| `ProgressFile.txt` | Saved reader choices |
| `MonsterClassUML.png` | UML class diagram |

---

## Background

MonsterBooks began with the idea of turning a monster-themed game into an interactive literary experience.

The project expanded into an experiment in building a statistical text-generation system from the ground up.

Instead of connecting to an existing language model, I wanted to explore how vocabulary, grammatical patterns, word relationships, and probability could be used to generate new text.

The project combines object-oriented programming, data structures, statistical modeling, and interactive storytelling.

## Limitations

MonsterBooks is an experimental statistical text generator, not a modern neural language model.

Its generated sentences are based on learned word and grammatical transition patterns. Statistical relationships do not guarantee semantic understanding or consistent long-range narrative coherence.

The project is an exploration of how far a custom statistical approach can go without relying on external language-generation services.

## Development

This project was developed independently as part of CSC 1720.

AI tools were used for learning, troubleshooting, and implementation assistance. The overall project concept and system structure were designed by the author.
