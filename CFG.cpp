#include <iostream>
#include <vector>
#include <string>
#include <set>
#include <map>
#include <sstream>
#include <algorithm>
using namespace std;

// Helper to trim leading and trailing whitespace/semicolons
string trim(const string& str) {
    size_t first = str.find_first_not_of(" \t\r\n;");
    if (first == string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n;");
    return str.substr(first, last - first + 1);
}

// Helper to extract target label after "goto"
string extractGotoLabel(const string& line) {
    size_t pos = line.find("goto");
    if (pos == string::npos) return "";
    // Ensure "goto" is a standalone keyword, not part of a variable name
    if (pos > 0 && isalnum(line[pos - 1])) return "";
    if (pos + 4 < line.size() && isalnum(line[pos + 4])) return "";
    
    return trim(line.substr(pos + 4));
}

int main() {
    int n;
    cout << "Enter number of statements: ";
    if (!(cin >> n) || n <= 0) return 0;

    cin.ignore(); // Moved outside the loop so it only clears the newline after 'n'

    vector<string> code(n + 1);
    map<string, int> labelMap;

    cout << "Enter three-address code:\n";
    for (int i = 1; i <= n; i++) {
        getline(cin, code[i]);
        code[i] = trim(code[i]);

        // Detect both standalone labels ("L1:") and inline labels ("L1: x = y + z")
        size_t colonPos = code[i].find(':');
        if (colonPos != string::npos) {
            string label = trim(code[i].substr(0, colonPos));
            if (!label.empty()) {
                labelMap[label] = i;
            }
        }
    }

    // Standard 3 Rules for Leaders:
    // 1. First statement is a leader
    // 2. Any target of a conditional or unconditional goto is a leader
    // 3. Any statement immediately following a conditional or unconditional goto is a leader
    set<int> leaders;
    leaders.insert(1);

    for (int i = 1; i <= n; i++) {
        string targetLabel = extractGotoLabel(code[i]);
        if (!targetLabel.empty()) {
            // Rule 2: Target of goto
            if (labelMap.count(targetLabel)) {
                leaders.insert(labelMap[targetLabel]);
            }
            // Rule 3: Statement immediately after goto
            if (i + 1 <= n) {
                leaders.insert(i + 1);
            }
        }
    }

    vector<int> start(leaders.begin(), leaders.end());
    vector<vector<int>> blocks;

    for (size_t i = 0; i < start.size(); i++) {
        vector<int> block;
        int end = (i + 1 < start.size()) ? start[i + 1] - 1 : n;
        for (int j = start[i]; j <= end; j++) {
            block.push_back(j);
        }
        blocks.push_back(block);
    }

    cout << "\nLEADERS:\n";
    for (int x : leaders)
        cout << x << " ";

    cout << "\n\nBASIC BLOCKS:\n";
    for (size_t i = 0; i < blocks.size(); i++) {
        cout << "B" << i + 1 << ":\n";
        for (int x : blocks[i])
            cout << "  " << x << ": " << code[x] << endl;
    }

    cout << "\nCONTROL FLOW GRAPH:\n";
    for (size_t i = 0; i < blocks.size(); i++) {
        int last = blocks[i].back();
        string s = code[last];

        cout << "B" << i + 1 << " -> ";
        bool found = false;

        string targetLabel = extractGotoLabel(s);
        if (!targetLabel.empty()) {
            // Jump edge
            if (labelMap.count(targetLabel)) {
                int target = labelMap[targetLabel];
                for (size_t j = 0; j < start.size(); j++) {
                    if (start[j] == target) {
                        cout << "B" << j + 1;
                        found = true;
                        break;
                    }
                }
            }

            // Fall-through edge ONLY if it is a conditional jump ("if ... goto ...")
            if (s.find("if") != string::npos && i + 1 < blocks.size()) {
                if (found) cout << ", ";
                cout << "B" << i + 2;
                found = true;
            }
        } else if (i + 1 < blocks.size()) {
            // Normal sequential fall-through
            cout << "B" << i + 2;
            found = true;
        }

        if (!found)
            cout << "EXIT";

        cout << endl;
    }

    cout << "\nCFG generated successfully.\n";
    return 0;
}