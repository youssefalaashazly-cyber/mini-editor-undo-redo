# Mini Editor: Undo / Redo Simulator

A console-based text editor written in C++ that simulates **Undo / Redo** using a custom **Stack** (linked list).
Instead of copying the whole document after every change, the editor stores only the **operation** that was made
(insert, delete or replace) and applies its inverse when you undo.

> Data Structures course project.

## Features

- **Add lines** by simply typing text and pressing Enter
- **Insert** a line at a specific position
- **Delete** a line
- **Replace** the text of a line
- **Undo / Redo** for every change
- **History view** of the undo and redo stacks
- **Find** text (shows every line that contains it)
- **Save / Load** text files
- Colored console interface (ANSI colors) that works on Windows, Linux and macOS

## Data Structures Used

| Structure | Where | Purpose |
|-----------|-------|---------|
| `Stack<T>` (custom, linked list, template) | `undoStack` | Stores performed operations (LIFO) |
| `Stack<T>` (custom, linked list, template) | `redoStack` | Stores undone operations |
| `vector<string>` | `lines` | Stores the document, one string per line |
| `struct Operation` | undo/redo items | Type, line index, old text, new text |

No `std::stack` is used: the stack is implemented from scratch with nodes, a destructor (no memory leaks)
and disabled copying.

## How Undo / Redo Works

Every change is saved as an `Operation`. Undo applies the **inverse** operation, Redo applies it again.

| Operation | Undo does | Redo does |
|-----------|-----------|-----------|
| Insert line | Deletes that line | Inserts it again |
| Delete line | Inserts the old text back | Deletes it again |
| Replace line | Restores the old text | Applies the new text again |

When a **new** change is made after an Undo, the redo stack is cleared, because the old redo history no longer
matches the document.

## Commands

| Command | Description |
|---------|-------------|
| `<text>` | Add a new line at the end |
| `:ins <n> <text>` | Insert a line before line `n` |
| `:del <n>` | Delete line `n` |
| `:rep <n> <text>` | Replace the text of line `n` |
| `:undo` | Undo the last change |
| `:redo` | Redo the last undone change |
| `:history` | Show the undo and redo stacks |
| `:find <text>` | Show all lines that contain the text |
| `:save [name]` | Save the document (uses the current name if omitted) |
| `:load <name>` | Load a file (clears the history) |
| `:exit` | Quit the editor |

Any unknown command starting with `:` shows an error instead of being added to the document.

## Build and Run

Requires a C++ compiler with C++11 support (g++, clang, MSVC).

```bash
g++ -std=c++11 MiniEditor.cpp -o MiniEditor
./MiniEditor
```

On Windows: `MiniEditor.exe`

## Example Session

```
> Hello
> World
> :ins 2 beautiful
> :del 1
> :undo
 >> Undo: Delete  line 1: Hello
> :undo
 >> Undo: Insert  line 2: beautiful
> :redo
 >> Redo: Insert  line 2: beautiful
> :rep 1 HELLO
> :find World
 >> Found 'World' in line(s): 3
> :save notes.txt
 >> Saved to 'notes.txt'.
```

## Complexity

| Operation | Time |
|-----------|------|
| Stack `push` / `pop` / `peek` | O(1) |
| Recording an operation | O(1) |
| Undo / Redo (stack part) | O(1) |
| Insert / delete in the line vector | O(n) in the worst case |
| Find | O(n * m) |

## Project Structure

```
.
├── MiniEditor.cpp   # Source code (Stack, Operation, Editor, main)
└── README.md
```

## Team

| Member | Responsibility |
|--------|----------------|
| Member 1 | `Stack<T>` implementation |
| Member 2 | Insert / Delete / Replace operations |
| Member 3 | Undo / Redo logic |
| Member 4 | Menu, input validation and display |
| Member 5 | Save / Load / Find, testing and report |

> Replace the names above with your team members' names.

## License

This project is for educational purposes.
