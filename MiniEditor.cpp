// ============================================================
//  Mini Editor: Undo / Redo Simulator
//  Data Structures Project - C++
//
//  Idea: instead of copying the whole document on every change,
//  we store only the OPERATION (insert / delete / replace).
//  Undo applies the inverse operation, Redo re-applies it.
//  Push / Pop are O(1) in time and each operation takes O(1) memory
//  (apart from the text of the line itself).
// ============================================================
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cstdlib>
using namespace std;

// ---------------- ANSI colors ----------------
const string RESET  = "\033[0m";
const string RED    = "\033[31m";
const string GREEN  = "\033[32m";
const string YELLOW = "\033[33m";
const string CYAN   = "\033[36m";

// ============================================================
//  Member 1: Generic Stack (linked list) - no STL stack
// ============================================================
template <typename T>
class Stack {
private:
    struct Node {
        T data;
        Node* next;
        Node(const T& d, Node* n) : data(d), next(n) {}
    };
    Node* topNode;
    int count;

public:
    Stack() : topNode(nullptr), count(0) {}

    // Destructor: frees every node (avoids memory leak)
    ~Stack() { clear(); }

    // Copying is disabled: two stacks must never share the same nodes
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;

    bool isEmpty() const { return topNode == nullptr; }
    int  size()    const { return count; }

    void push(const T& value) {
        topNode = new Node(value, topNode);
        count++;
    }

    // returns false if the stack is empty
    bool pop(T& out) {
        if (isEmpty()) return false;
        Node* temp = topNode;
        out = temp->data;
        topNode = temp->next;
        delete temp;
        count--;
        return true;
    }

    bool peek(T& out) const {
        if (isEmpty()) return false;
        out = topNode->data;
        return true;
    }

    void clear() {
        T dummy;
        while (pop(dummy)) {}
    }

    // Copies the stack content (top first) - used by :history
    vector<T> toVector() const {
        vector<T> v;
        for (Node* cur = topNode; cur != nullptr; cur = cur->next)
            v.push_back(cur->data);
        return v;
    }
};

// ============================================================
//  Operation: one change made to the document
// ============================================================
enum OpType { INSERT, DELETE_LINE, REPLACE };

struct Operation {
    OpType type;
    int    index;     // 0-based line index
    string newText;   // text after the operation (INSERT / REPLACE)
    string oldText;   // text before the operation (DELETE_LINE / REPLACE)

    Operation() : type(INSERT), index(0) {}
};

// ============================================================
//  Member 2 + 3: Editor (document + operations + undo/redo)
// ============================================================
class Editor {
private:
    vector<string> lines;
    Stack<Operation> undoStack;
    Stack<Operation> redoStack;
    string fileName;
    string status;

    // ---- low-level helpers that really change the document ----
    void applyInsert(int idx, const string& text) {
        lines.insert(lines.begin() + idx, text);
    }
    void applyDelete(int idx) {
        lines.erase(lines.begin() + idx);
    }
    void applyReplace(int idx, const string& text) {
        lines[idx] = text;
    }

    // Execute a NEW operation by the user: record it + clear redo
    void record(const Operation& op) {
        undoStack.push(op);
        redoStack.clear();   // a new change makes the old redo history invalid
    }

    static string describe(const Operation& op) {
        string n = to_string(op.index + 1);
        switch (op.type) {
            case INSERT:      return "Insert  line " + n + ": " + op.newText;
            case DELETE_LINE: return "Delete  line " + n + ": " + op.oldText;
            default:          return "Replace line " + n + ": " + op.oldText + "  ->  " + op.newText;
        }
    }

    static void clearScreen() {
#ifdef _WIN32
        system("cls");
#else
        system("clear");
#endif
    }

public:
    Editor() : fileName("untitled.txt") {}

    // ---------------- editing commands ----------------
    // pos = 1..size+1 ; pos == 0 means "append at the end"
    void insertLine(int pos, const string& text) {
        int size = (int)lines.size();
        if (pos == 0) pos = size + 1;
        if (pos < 1 || pos > size + 1) {
            status = RED + " >> Error: invalid position (1.." + to_string(size + 1) + ")." + RESET;
            return;
        }
        Operation op;
        op.type = INSERT;
        op.index = pos - 1;
        op.newText = text;
        applyInsert(op.index, text);
        record(op);
        status = GREEN + " >> Inserted at line " + to_string(pos) + "." + RESET;
    }

    void deleteLine(int pos) {
        if (pos < 1 || pos > (int)lines.size()) {
            status = RED + " >> Error: line " + to_string(pos) + " does not exist." + RESET;
            return;
        }
        Operation op;
        op.type = DELETE_LINE;
        op.index = pos - 1;
        op.oldText = lines[op.index];
        applyDelete(op.index);
        record(op);
        status = GREEN + " >> Deleted line " + to_string(pos) + "." + RESET;
    }

    void replaceLine(int pos, const string& text) {
        if (pos < 1 || pos > (int)lines.size()) {
            status = RED + " >> Error: line " + to_string(pos) + " does not exist." + RESET;
            return;
        }
        Operation op;
        op.type = REPLACE;
        op.index = pos - 1;
        op.oldText = lines[op.index];
        op.newText = text;
        applyReplace(op.index, text);
        record(op);
        status = GREEN + " >> Replaced line " + to_string(pos) + "." + RESET;
    }

    // ---------------- Undo / Redo ----------------
    void undo() {
        Operation op;
        if (!undoStack.pop(op)) {
            status = RED + " >> Nothing to undo." + RESET;
            return;
        }
        // apply the INVERSE of the operation
        switch (op.type) {
            case INSERT:      applyDelete(op.index);                 break;
            case DELETE_LINE: applyInsert(op.index, op.oldText);     break;
            case REPLACE:     applyReplace(op.index, op.oldText);    break;
        }
        redoStack.push(op);
        status = YELLOW + " >> Undo: " + describe(op) + RESET;
    }

    void redo() {
        Operation op;
        if (!redoStack.pop(op)) {
            status = RED + " >> Nothing to redo." + RESET;
            return;
        }
        // apply the operation again
        switch (op.type) {
            case INSERT:      applyInsert(op.index, op.newText);     break;
            case DELETE_LINE: applyDelete(op.index);                 break;
            case REPLACE:     applyReplace(op.index, op.newText);    break;
        }
        undoStack.push(op);
        status = YELLOW + " >> Redo: " + describe(op) + RESET;
    }

    // ---------------- search ----------------
    void find(const string& query) {
        string result;
        for (size_t i = 0; i < lines.size(); i++) {
            if (lines[i].find(query) != string::npos)
                result += (result.empty() ? "" : ", ") + to_string(i + 1);
        }
        if (result.empty())
            status = RED + " >> '" + query + "' not found." + RESET;
        else
            status = GREEN + " >> Found '" + query + "' in line(s): " + result + RESET;
    }

    // ---------------- files ----------------
    void save(string name) {
        if (name.empty()) name = fileName;
        ofstream out(name.c_str());
        if (!out.is_open()) {
            status = RED + " >> Error: could not save '" + name + "'." + RESET;
            return;
        }
        for (size_t i = 0; i < lines.size(); i++) out << lines[i] << "\n";
        fileName = name;
        status = GREEN + " >> Saved to '" + name + "'." + RESET;
    }

    void load(const string& name) {
        ifstream in(name.c_str());
        if (!in.is_open()) {
            status = RED + " >> Error: could not open '" + name + "'." + RESET;
            return;
        }
        lines.clear();
        string line;
        while (getline(in, line)) lines.push_back(line);
        undoStack.clear();   // history of the old document is meaningless now
        redoStack.clear();
        fileName = name;
        status = GREEN + " >> Loaded '" + name + "' (history cleared)." + RESET;
    }

    // ---------------- display ----------------
    void showHistory() {
        clearScreen();
        cout << CYAN << "=============== HISTORY ===============" << RESET << endl;
        vector<Operation> u = undoStack.toVector();
        vector<Operation> r = redoStack.toVector();
        cout << YELLOW << "Undo stack (top first): " << u.size() << RESET << endl;
        for (size_t i = 0; i < u.size(); i++) cout << "  " << (i + 1) << ") " << describe(u[i]) << endl;
        cout << YELLOW << "Redo stack (top first): " << r.size() << RESET << endl;
        for (size_t i = 0; i < r.size(); i++) cout << "  " << (i + 1) << ") " << describe(r[i]) << endl;
        cout << "\nPress Enter to go back...";
        string dummy;
        getline(cin, dummy);
    }

    void display() {
        clearScreen();
        cout << CYAN << "==========================================================" << RESET << endl;
        cout << "  " << YELLOW << "MINI EDITOR" << RESET << "  |  File: " << fileName
             << "  |  Undo: " << undoStack.size() << "  Redo: " << redoStack.size() << endl;
        cout << CYAN << "==========================================================" << RESET << endl;
        if (lines.empty()) cout << "  (empty document)" << endl;
        for (size_t i = 0; i < lines.size(); i++)
            cout << (i + 1) << "\t| " << lines[i] << endl;
        cout << CYAN << "==========================================================" << RESET << endl;
        cout << YELLOW << " Commands:" << RESET << endl
             << "  <text>              add a line at the end" << endl
             << "  :ins <n> <text>     insert before line n" << endl
             << "  :del <n>            delete line n" << endl
             << "  :rep <n> <text>     replace line n" << endl
             << "  :undo  :redo  :history" << endl
             << "  :find <text>  :save [name]  :load <name>  :exit" << endl;
        cout << CYAN << "----------------------------------------------------------" << RESET << endl;
        if (!status.empty()) {
            cout << status << endl;
            status = "";
        }
    }

    // ---------------- main loop ----------------
    // Splits "word rest of line" into word + rest
    static void splitFirst(const string& s, string& first, string& rest) {
        size_t sp = s.find(' ');
        if (sp == string::npos) { first = s; rest = ""; return; }
        first = s.substr(0, sp);
        size_t start = s.find_first_not_of(' ', sp);
        rest = (start == string::npos) ? "" : s.substr(start);
    }

    static bool toInt(const string& s, int& out) {
        if (s.empty()) return false;
        for (size_t i = 0; i < s.size(); i++)
            if (s[i] < '0' || s[i] > '9') return false;
        out = atoi(s.c_str());
        return true;
    }

    void run() {
        string input;
        while (true) {
            display();
            cout << "> ";
            if (!getline(cin, input)) break;   // end of input

            // normal text -> append a line
            if (input.empty() || input[0] != ':') {
                insertLine(0, input);
                continue;
            }

            string cmd, args;
            splitFirst(input, cmd, args);

            if (cmd == ":exit") {
                break;
            } else if (cmd == ":undo") {
                undo();
            } else if (cmd == ":redo") {
                redo();
            } else if (cmd == ":history") {
                showHistory();
            } else if (cmd == ":save") {
                save(args);
            } else if (cmd == ":load") {
                if (args.empty()) status = RED + " >> Usage: :load <filename>" + RESET;
                else load(args);
            } else if (cmd == ":find") {
                if (args.empty()) status = RED + " >> Usage: :find <text>" + RESET;
                else find(args);
            } else if (cmd == ":del") {
                int n;
                if (toInt(args, n)) deleteLine(n);
                else status = RED + " >> Usage: :del <line_number>" + RESET;
            } else if (cmd == ":ins" || cmd == ":rep") {
                string numStr, text;
                splitFirst(args, numStr, text);
                int n;
                if (!toInt(numStr, n)) {
                    status = RED + " >> Usage: " + cmd + " <line_number> <text>" + RESET;
                } else if (cmd == ":ins") {
                    insertLine(n, text);
                } else {
                    replaceLine(n, text);
                }
            } else {
                status = RED + " >> Unknown command: " + cmd + RESET;
            }
        }
    }
};

int main() {
    Editor editor;
    editor.run();
    return 0;
}
