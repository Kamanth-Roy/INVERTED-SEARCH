# 🔍 Inverted Search Using C

## 📌 Introduction

Inverted Search is a menu-driven application developed using the C programming language, hashing and singly linked lists. It builds an inverted index for multiple text files, allowing users to search for words and retrieve their corresponding filenames and occurrence counts.
Instead of repeatedly scanning every text file, the application creates an organized database to improve the efficiency of searching and retrieving information.

## 🎯 Purpose of the Project

- Implement an efficient text indexing and searching system.
- Understand the practical implementation of hashing and linked lists.
- Retrieve word occurrences across multiple text files.
- Avoid repeated file scanning during search operations.
- Store and restore indexed data for future use.
- Improve programming, debugging and memory management skills in C.

## 🚀 Key Features

 Create Database | Reads text files and creates an inverted index. 
 Display Database | Displays indexed words, filenames and occurrence counts. 
 Search Database | Retrieves files containing the searched word. 
 Update Database | Adds new text files to the existing database. 
 Save Database | Saves the database into a backup file. 
 Load Database | Restores a previously saved database. 
 Case-Insensitive Search | Treats uppercase and lowercase words equally.
 Duplicate Prevention | Prevents repeated indexing of the same file. 
 File Validation | Checks file extensions, existence and empty files. 
 Memory Management | Dynamically allocates and releases memory. 
 Multiword Search | Ranks files based on matching search terms. 

## 🧠 Concepts and Technologies Used

- C Programming
- Data Structures and Algorithms
- Hashing
- Hash Collision Handling
- Singly Linked Lists
- Nested Linked Lists
- Structures and Pointers
- Dynamic Memory Allocation
- File Handling
- Command-Line Arguments
- String Manipulation
- Modular Programming
- Input Validation
- Error Handling

## ⚙️ Working Principle

1. Accept text filenames through command-line arguments.
2. Validate the supplied files.
3. Store valid filenames in a singly linked list.
4. Read words from each text file.
5. Normalize words to lowercase.
6. Calculate the corresponding hash index.
7. Create or update main nodes and sub nodes.
8. Store filenames and word occurrence counts.
9. Retrieve matching information during search operations.

## 📂 Project Structure

InvertedSearch
├── main.c
├── inverted.h
├── files.c
├── create.c
├── display.c
├── search.c
├── save.c
├── load.c
├── file1.txt
├── file2.txt
├── index.txt
├── Makefile
├── README.md
└── tests/

## 💻 Compilation and Execution

### Prerequisites

- GCC Compiler
- Linux, Ubuntu or WSL
- Basic knowledge of C programming

### Step 1: Compile the project
gcc *.c -o inverted

### Step 2: Execute the program

Using a single text file:

./inverted file1.txt

Using multiple text files:

./inverted file1.txt file2.txt

If no filename is provided:

Invalid arguments!
Usage: ./inverted file1.txt [file2.txt ...]

## 📋 Application Menu

----- INVERTED SEARCH -----

1. Create Database
2. Display Database
3. Search Database
4. Update Database (add file)
5. Save Database
6. Load Database
7. Exit

## 🌐 Real-World Applications

- Document search systems
- Search engine fundamentals
- Keyword indexing
- Log-file analysis
- Digital libraries
- Information retrieval systems
- Text-based file searching

## 📈 Advantages

- Avoids repeatedly scanning original text files.
- Organizes word and file information efficiently.
- Supports incremental database updates.
- Provides persistent database storage through backups.
- Uses modular and reusable functions.
- Supports case-insensitive searching.

## 🎓 Key Challenges and Learnings

- Implemented hashing and handled hash collisions using linked lists.
- Managed nested linked-list structures using pointers.
- Implemented efficient word occurrence counting.
- Prevented duplicate indexing during database creation and updating.
- Handled database serialization and restoration.
- Improved debugging, file handling and dynamic memory management skills.

## 🔮 Future Enhancements

- Support additional file formats.
- Implement live file removal and re-indexing.
- Improve the hash function for larger datasets.
- Add Unicode-aware searching.
- Develop a graphical user interface.

## ✅ Conclusion

The Inverted Search project demonstrates the practical application of data structures and algorithms in developing an efficient text indexing and retrieval system.
By combining hashing, singly linked lists, file handling and dynamic memory allocation, the application provides organized word searching, database management and persistent storage.
This project strengthened my understanding of C programming, problem-solving and modular software development.
