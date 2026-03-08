#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#include <cctype>
#include <set>
#include <io.h>
#include <fcntl.h>

// EXTERNAL FILES
#include "if.h"

using namespace std;

// ---------------- VARIABLES ----------------
unordered_map<string, string> variables;

// ---------------- RESERVED KEYWORDS ----------------
set<string> keywords = {"print", "input", "if", "else", "endif", "set"};

// ---------------- UTILITY FUNCTIONS ----------------

// Split a line into tokens (handles quotes)
vector<string> split(const string &line)
{
    vector<string> tokens;
    string token;
    bool inQuotes = false;

    for (char c : line)
    {
        if (c == '"')
        {
            inQuotes = !inQuotes;
            token += c;
        }
        else if (c == ' ' && !inQuotes)
        {
            if (!token.empty())
            {
                tokens.push_back(token);
                token = "";
            }
        }
        else
        {
            token += c;
        }
    }
    if (!token.empty())
        tokens.push_back(token);
    return tokens;
}

// Remove single-line comments ($$)
string removeComments(const string &line)
{
    size_t pos = line.find("$$");
    if (pos != string::npos)
    {
        return line.substr(0, pos);
    }
    return line;
}

// Tokenize expression for math
vector<string> tokenize(const string &s)
{
    vector<string> tokens;
    string current;

    for (int i = 0; i < s.size(); i++)
    {
        char c = s[i];
        if (isspace(c))
            continue;

        if (isdigit(c))
        {
            current += c;
            if (i == s.size() - 1 || !isdigit(s[i + 1]))
            {
                tokens.push_back(current);
                current = "";
            }
        }
        else if (isalpha(c))
        {
            current += c;
            if (i == s.size() - 1 || !isalnum(s[i + 1]))
            {
                tokens.push_back(current);
                current = "";
            }
        }
        else
        {
            string op;
            op += c;
            tokens.push_back(op);
        }
    }
    return tokens;
}

// Evaluate tokens with + - * /
int evaluate_tokens(vector<string> tokens)
{
    // replace vars with their values
    for (auto &t : tokens)
    {
        if (variables.count(t))
            t = variables[t];
    }

    // handle * / %
    for (int i = 0; i < tokens.size(); i++)
    {
        if (tokens[i] == "*" || tokens[i] == "/" || tokens[i] == "%")
        {
            int left = stoi(tokens[i - 1]);
            int right = stoi(tokens[i + 1]);

            if ((tokens[i] == "/" || tokens[i] == "%") && right == 0)
            {
                cerr << "Error: division or modulus by zero\n";
                exit(1);
            }

            int result;
            if (tokens[i] == "*")
                result = left * right;
            else if (tokens[i] == "/")
                result = left / right;
            else // %
                result = left % right;

            tokens[i - 1] = to_string(result);
            tokens.erase(tokens.begin() + i, tokens.begin() + i + 2);
            i--;
        }
    }

    // handle + and -
    int total = stoi(tokens[0]);
    for (int i = 1; i < tokens.size(); i += 2)
    {
        string op = tokens[i];
        int val = stoi(tokens[i + 1]);
        total = (op == "+") ? total + val : total - val;
    }

    return total;
}

int parse_expression(const string &expr)
{
    vector<string> tokens = tokenize(expr);
    return evaluate_tokens(tokens);
}

// ---------------- EXECUTE LINE ----------------
void execute_line(string line)
{
    // Remove single-line comments
    line = removeComments(line);

    // Trim spaces
    line.erase(0, line.find_first_not_of(" \t"));
    line.erase(line.find_last_not_of(" \t") + 1);

    if (line.empty())
        return;

    vector<string> tokens = split(line);
    if (tokens.empty())
        return;

    // PRINT
    if (tokens[0] == "print")
    {
        string output;
        for (int i = 1; i < tokens.size(); i++)
        {
            string tok = tokens[i];
            if (tok[0] == '"' && tok.back() == '"')
            {
                output += tok.substr(1, tok.length() - 2);
            }
            else if (variables.count(tok))
            {
                output += variables[tok];
            }
            else
            {
                output += tok;
            }
            if (i != tokens.size() - 1)
                output += " ";
        }
        cout << output << "\n";
        return;
    }

    // INPUT
    if (tokens[0] == "input")
    {
        if (tokens.size() != 2)
        {
            cerr << "Error: invalid input syntax. Usage: input varName\n";
            exit(1);
        }
        string varName = tokens[1];
        if (keywords.count(varName))
        {
            cerr << "Error: '" << varName << "' is a reserved keyword and cannot be used as a variable.\n";
            exit(1);
        }
        string value;
        getline(cin, value);
        variables[varName] = value;
        return;
    }

    // SET
    if (tokens[0] == "set")
    {
        if (tokens.size() < 4 || tokens[2] != "=")
        {
            cerr << "Error: invalid set syntax. Usage: set varName = expression\n";
            exit(1);
        }
        string varName = tokens[1];
        if (keywords.count(varName))
        {
            cerr << "Error: '" << varName << "' is a reserved keyword and cannot be used as a variable.\n";
            exit(1);
        }

        string expr;
        for (int i = 3; i < tokens.size(); i++)
        {
            expr += tokens[i];
            if (i != tokens.size() - 1)
                expr += " ";
        }

        int value = parse_expression(expr);
        variables[varName] = to_string(value);
        return;
    }

    cerr << "Error: Unknown command -> " << tokens[0] << endl;
    exit(1);
}

// ---------------- MAIN ----------------
int main(int argc, char **argv)
{
    if (argc < 2)
    {
        cout << "Usage: ./base <file.glang>\n";
        return 1;
    }

    string filename = argv[1];
    if (filename.size() < 6 || filename.substr(filename.size() - 6) != ".glang")
    {
        cerr << "Error: Only .glang files are allowed!\n";
        return 1;
    }

    ifstream file(argv[1]);
    if (!file.is_open())
    {
        cout << "Could not open file.\n";
        return 1;
    }

    string line;
    bool inMultiComment = false;

    vector<string> lines;

    // ---------- LOAD FILE ----------
    while (getline(file, line))
    {
        line.erase(0, line.find_first_not_of(" \t"));
        line.erase(line.find_last_not_of(" \t") + 1);

        if (line.empty())
            continue;

        if (line.find("$$$") != string::npos)
        {
            inMultiComment = !inMultiComment;
            continue;
        }

        if (inMultiComment)
            continue;

        size_t singleComment = line.find("$$");
        if (singleComment != string::npos)
        {
            line = line.substr(0, singleComment);
        }

        if (!line.empty())
            lines.push_back(line);
    }

    // ---------- EXECUTION ----------
    for (int i = 0; i < lines.size(); i++)
    {
        string current = lines[i];
        vector<string> tokens = split(current);

        if (tokens.empty())
            continue;

        // IF block (handled fully in if.h)
        if (tokens[0] == "if")
        {
            execute_if_block(lines, i);
            continue;
        }

        // Skip control keywords
        if (tokens[0] == "else" || tokens[0] == "endif")
            continue;

        // Normal statement
        execute_line(current);
    }

#ifdef _WIN32
    if (_isatty(_fileno(stdin)))
    {
        cout << "\nPress Enter to exit...";
        cin.get();
    }
#endif
    return 0;
}
