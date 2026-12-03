#include <bits/stdc++.h>
using namespace std;

map<char, vector<string>> grammar;
map<char, set<char>> first;
map<char, set<char>> follow;
set<char> nonTerminals;
map<char, map<char, vector<string>>> parsingTable;

bool isNonTerminal(char symbol)
{
    return symbol >= 'A' && symbol <= 'Z';
}

bool firstOfString(
    const string &str,
    map<char, set<char>> &first,
    set<char> &result)
{
    if (str == "#")
    {
        result.insert('#');
        return true;
    }

    bool allNullable = true;

    for (char symbol : str)
    {
        if (!isNonTerminal(symbol))
        {
            result.insert(symbol);
            allNullable = false;
            break;
        }

        for (char c : first[symbol])
        {
            if (c != '#')
                result.insert(c);
        }

        if (first[symbol].count('#') == 0)
        {
            allNullable = false;
            break;
        }
    }

    if (allNullable)
        result.insert('#');

    return allNullable;
}

void find_first(
    map<char, vector<string>> &grammar,
    set<char> &nonTerminals,
    map<char, set<char>> &first)
{
    bool changed = true;

    while (changed)
    {
        changed = false;

        for (char lhs : nonTerminals)
        {
            for (const string &rhs : grammar[lhs])
            {
                set<char> temp;
                firstOfString(rhs, first, temp);

                for (char c : temp)
                {
                    if (first[lhs].insert(c).second)
                        changed = true;
                }
            }
        }
    }
}

void find_follow(
    map<char, vector<string>> &grammar,
    set<char> &nonTerminals,
    map<char, set<char>> &first,
    map<char, set<char>> &follow,
    char startSymbol)
{
    follow[startSymbol].insert('$');

    bool changed = true;

    while (changed)
    {
        changed = false;

        for (auto &rule : grammar)
        {
            char lhs = rule.first;

            for (const string &rhs : rule.second)
            {
                for (int i = 0; i < (int)rhs.size(); i++)
                {
                    char current = rhs[i];

                    if (!isNonTerminal(current))
                        continue;

                    string beta = rhs.substr(i + 1);

                    if (beta.empty())
                    {
                        for (char c : follow[lhs])
                        {
                            if (follow[current].insert(c).second)
                                changed = true;
                        }
                        continue;
                    }

                    set<char> firstBeta;
                    bool betaNullable =
                        firstOfString(beta, first, firstBeta);

                    for (char c : firstBeta)
                    {
                        if (c != '#' &&
                            follow[current].insert(c).second)
                            changed = true;
                    }

                    if (betaNullable)
                    {
                        for (char c : follow[lhs])
                        {
                            if (follow[current].insert(c).second)
                                changed = true;
                        }
                    }
                }
            }
        }
    }
}

char getNewNonTerminal()
{
    char newNT = 'Z';

    while (nonTerminals.count(newNT))
    {
        newNT--;

        if (newNT < 'A')
        {
            cout << "Not enough non-terminals available.\n";
            exit(1);
        }
    }

    nonTerminals.insert(newNT);
    return newNT;
}

void remove_left_recursion()
{
    vector<char> nts(
        nonTerminals.begin(),
        nonTerminals.end());

    for (char x : nts)
    {
        vector<string> alpha, beta;

        for (string rule : grammar[x])
        {
            if (!rule.empty() && rule[0] == x)
                alpha.push_back(rule.substr(1));
            else
                beta.push_back(rule);
        }

        if (alpha.empty())
            continue;

        char x_dash = getNewNonTerminal();

        grammar[x].clear();

        for (string b : beta)
            grammar[x].push_back(b + string(1, x_dash));

        for (string a : alpha)
            grammar[x_dash].push_back(
                a + string(1, x_dash));

        grammar[x_dash].push_back("#");
    }
}

void left_factor()
{
    bool changed = true;

    while (changed)
    {
        changed = false;

        vector<char> nts(
            nonTerminals.begin(),
            nonTerminals.end());

        for (char nt : nts)
        {
            vector<string> &rules = grammar[nt];

            if (rules.size() < 2)
                continue;

            string commonPrefix = "";

            for (int i = 0; i < (int)rules.size(); i++)
            {
                for (int j = i + 1; j < (int)rules.size(); j++)
                {
                    string prefix = "";
                    int len = min(
                        rules[i].size(),
                        rules[j].size());

                    for (int k = 0; k < len; k++)
                    {
                        if (rules[i][k] == rules[j][k])
                            prefix += rules[i][k];
                        else
                            break;
                    }

                    if (prefix.size() > commonPrefix.size())
                        commonPrefix = prefix;
                }
            }

            if (commonPrefix.empty())
                continue;

            vector<string> grouped, remaining;

            for (string rule : rules)
            {
                if (rule.substr(0, commonPrefix.size()) == commonPrefix)
                    grouped.push_back(rule);
                else
                    remaining.push_back(rule);
            }

            if (grouped.size() < 2)
                continue;

            char newNT = getNewNonTerminal();

            remaining.push_back(
                commonPrefix + string(1, newNT));

            grammar[nt] = remaining;

            for (string rule : grouped)
            {
                string suffix =
                    rule.substr(commonPrefix.size());

                if (suffix.empty())
                    suffix = "#";

                grammar[newNT].push_back(suffix);
            }

            changed = true;
            break;
        }
    }
}

bool build_parsing_table()
{
    parsingTable.clear();

    set<char> terminals;

    for (auto &rule : grammar)
    {
        for (string rhs : rule.second)
        {
            for (char symbol : rhs)
            {
                if (!isNonTerminal(symbol) && symbol != '#')
                    terminals.insert(symbol);
            }
        }
    }

    terminals.insert('$');

    for (auto &rule : grammar)
    {
        char lhs = rule.first;

        for (string rhs : rule.second)
        {
            set<char> firstAlpha;
            bool nullable =
                firstOfString(rhs, first, firstAlpha);

            for (char terminal : firstAlpha)
            {
                if (terminal != '#')
                    parsingTable[lhs][terminal].push_back(rhs);
            }

            if (nullable)
            {
                for (char terminal : follow[lhs])
                {
                    parsingTable[lhs][terminal].push_back(rhs);
                }
            }
        }
    }

    bool isLL1 = true;

    for (auto &row : parsingTable)
    {
        for (auto &cell : row.second)
        {
            if (cell.second.size() > 1)
            {
                isLL1 = false;

                cout << "\nConflict at ["
                     << row.first << ", "
                     << cell.first << "]: ";

                for (string production : cell.second)
                {
                    cout << row.first << "->"
                         << production << " ";
                }

                cout << endl;
            }
        }
    }

    cout << "\n========== LL(1) PARSING TABLE ==========\n\n";

    cout << setw(10) << " ";

    for (char terminal : terminals)
        cout << setw(15) << terminal;

    cout << "\n";

    cout << string(
                10 + 15 * terminals.size(),
                '-')
         << "\n";

    for (char nt : nonTerminals)
    {
        cout << setw(10) << nt;

        for (char terminal : terminals)
        {
            string entry = "";

            if (parsingTable[nt][terminal].size() == 1)
            {
                entry =
                    string(1, nt) + "->" +
                    parsingTable[nt][terminal][0];
            }
            else if (parsingTable[nt][terminal].size() > 1)
            {
                entry = "CONFLICT";
            }

            cout << setw(15) << entry;
        }

        cout << "\n";
    }

    if (isLL1)
        cout << "\nGrammar is LL(1).\n";
    else
        cout << "\nGrammar is NOT LL(1).\n";

    return isLL1;
}

void parse_string(
    const string &input,
    char startSymbol)
{
    string inputBuffer = input + "$";

    vector<char> st;
    st.push_back('$');
    st.push_back(startSymbol);

    int inputPointer = 0;

    cout << "\n========== PARSING STEPS ==========\n\n";

    cout << left
         << setw(25) << "STACK"
         << setw(25) << "INPUT"
         << "ACTION\n";

    cout << string(75, '-') << "\n";

    while (!st.empty())
    {
        string stackString;

        for (char c : st)
            stackString += c;

        string remainingInput =
            inputBuffer.substr(inputPointer);

        char top = st.back();
        char currentInput = inputBuffer[inputPointer];

        if (top == '$' && currentInput == '$')
        {
            cout << left
                 << setw(25) << stackString
                 << setw(25) << remainingInput
                 << "ACCEPT\n";

            return;
        }

        if (!isNonTerminal(top))
        {
            if (top == currentInput)
            {
                cout << left
                     << setw(25) << stackString
                     << setw(25) << remainingInput
                     << "Match " << currentInput << "\n";

                st.pop_back();
                inputPointer++;
            }
            else
            {
                cout << left
                     << setw(25) << stackString
                     << setw(25) << remainingInput
                     << "ERROR: terminal mismatch\n";

                cout << "\nREJECT\n";
                return;
            }

            continue;
        }

        if (parsingTable[top][currentInput].empty())
        {
            cout << left
                 << setw(25) << stackString
                 << setw(25) << remainingInput
                 << "ERROR: no production\n";

            cout << "\nREJECT\n";
            return;
        }

        if (parsingTable[top][currentInput].size() > 1)
        {
            cout << left
                 << setw(25) << stackString
                 << setw(25) << remainingInput
                 << "ERROR: table conflict\n";

            cout << "\nREJECT\n";
            return;
        }

        string rhs =
            parsingTable[top][currentInput][0];

        cout << left
             << setw(25) << stackString
             << setw(25) << remainingInput
             << top << " -> " << rhs << "\n";

        st.pop_back();

        if (rhs != "#")
        {
            for (int i = rhs.size() - 1; i >= 0; i--)
                st.push_back(rhs[i]);
        }
    }

    cout << "\nREJECT\n";
}

int main()
{
    int n;
    char startSymbol;

    cout << "Enter n: ";
    cin >> n;

    cout << "Enter productions:\n";

    for (int i = 0; i < n; i++)
    {
        string s;
        cin >> s;

        int pos = s.find("->");

        if (pos == string::npos ||
            s.size() < 4 ||
            !isNonTerminal(s[0]))
        {
            cout << "Invalid production: "
                 << s << endl;
            return 1;
        }

        char lhs = s[0];

        if (i == 0)
            startSymbol = lhs;

        nonTerminals.insert(lhs);

        string rhs = s.substr(pos + 2);
        string temp = "";

        for (int j = 0; j <= (int)rhs.size(); j++)
        {
            if (j == (int)rhs.size() ||
                rhs[j] == '|')
            {
                if (!temp.empty())
                    grammar[lhs].push_back(temp);

                temp = "";
            }
            else
            {
                temp += rhs[j];
            }
        }
    }

    remove_left_recursion();
    left_factor();

    cout << "\n========== TRANSFORMED GRAMMAR ==========\n";

    for (auto &rule : grammar)
    {
        cout << rule.first << " -> ";

        for (int i = 0; i < (int)rule.second.size(); i++)
        {
            cout << rule.second[i];

            if (i != (int)rule.second.size() - 1)
                cout << " | ";
        }

        cout << "\n";
    }

    find_first(
        grammar,
        nonTerminals,
        first);

    cout << "\n========== FIRST ==========\n";

    for (char nt : nonTerminals)
    {
        cout << "FIRST(" << nt << ") = { ";

        for (char c : first[nt])
            cout << c << " ";

        cout << "}\n";
    }

    find_follow(
        grammar,
        nonTerminals,
        first,
        follow,
        startSymbol);

    cout << "\n========== FOLLOW ==========\n";

    for (char nt : nonTerminals)
    {
        cout << "FOLLOW(" << nt << ") = { ";

        for (char c : follow[nt])
            cout << c << " ";

        cout << "}\n";
    }

    bool isLL1 = build_parsing_table();

    if (isLL1)
    {
        string input;

        cout << "\nEnter input string: ";
        cin >> input;

        parse_string(input, startSymbol);
    }
    else
    {
        cout << "\nCannot parse because grammar is not LL(1).\n";
    }

    return 0;
}