#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <map>
#include <tuple>
#include <algorithm>
#include <iomanip>
using namespace std;

struct Node {
    string op;
    int left = -1, right = -1;
    string value;
    vector<string> labels;
};

vector<Node> dag;
map<string, int> varNode;
map<tuple<string, int, int>, int> exprNode;

int getLeaf(const string& val) {
    if (varNode.count(val)) return varNode[val];
    dag.push_back({"leaf", -1, -1, val, {}});
    return varNode[val] = dag.size() - 1;
}

int main() {
    int n;
    cout << "Enter number of TAC instructions: ";
    if (!(cin >> n) || n <= 0) return 0;
    cin.ignore();

    int commonCount = 0, origOps = 0;
    cout << "\nEnter Three-Address Code:\n";

    for (int i = 0; i < n; i++) {
        string line, lhs, eq, a, op, b;
        cout << i + 1 << ". ";
        getline(cin, line);

        // Normalize '=' spacing so "a=x+y" or "a = x + y" both parse cleanly
        size_t pos = line.find('=');
        if (pos == string::npos) continue;
        lhs = line.substr(0, pos);
        stringstream ss(lhs + " = " + line.substr(pos + 1));
        ss >> lhs >> eq >> a >> op >> b;

        int res, left = getLeaf(a);

        if (op.empty()) {
            res = left; // Copy instruction (e.g., b = a)
        } else {
            origOps++;
            int right = getLeaf(b);
            int l = left, r = right;
            if ((op == "+" || op == "*") && l > r) swap(l, r);

            auto key = make_tuple(op, l, r);
            if (exprNode.count(key)) {
                res = exprNode[key];
                commonCount++;
            } else {
                dag.push_back({op, l, r, "", {}});
                res = exprNode[key] = dag.size() - 1;
            }
        }

        // Reassign variable label to the new node
        if (varNode.count(lhs)) {
            auto& oldLabels = dag[varNode[lhs]].labels;
            oldLabels.erase(remove(oldLabels.begin(), oldLabels.end(), lhs), oldLabels.end());
        }
        varNode[lhs] = res;
        if (find(dag[res].labels.begin(), dag[res].labels.end(), lhs) == dag[res].labels.end())
            dag[res].labels.push_back(lhs);
    }

    // Display DAG
    cout << "\nDAG REPRESENTATION\n";
    cout << left << setw(6) << "Node" << setw(10) << "Op" << setw(8) << "Left" << setw(8) << "Right" << "Labels\n";
    for (int i = 0; i < (int)dag.size(); i++) {
        cout << left << setw(6) << i << setw(10) << dag[i].op
             << setw(8) << (dag[i].left == -1 ? "-" : to_string(dag[i].left))
             << setw(8) << (dag[i].right == -1 ? "-" : to_string(dag[i].right));
        if (dag[i].op == "leaf") cout << dag[i].value << " ";
        for (const auto& lbl : dag[i].labels) cout << lbl << " ";
        cout << '\n';
    }

    // Track nodes used as inputs to other nodes
    vector<bool> isChild(dag.size(), false);
    for (const auto& node : dag) {
        if (node.left != -1) isChild[node.left] = true;
        if (node.right != -1) isChild[node.right] = true;
    }

    // Generate Optimized TAC (bottom-up naturally visits children before parents)
    vector<string> rep(dag.size());
    vector<string> optCode;

    for (int i = 0; i < (int)dag.size(); i++) {
        if (dag[i].op == "leaf") {
            rep[i] = dag[i].value;
            continue;
        }
        // Skip dead expressions (not used by any node and has no labels)
        if (isChild[i] == false && dag[i].labels.empty()) continue;

        string target = dag[i].labels.empty() ? "t" + to_string(i)
                      : (!isChild[i] ? dag[i].labels.back() : dag[i].labels.front());

        rep[i] = target;
        optCode.push_back(target + " = " + rep[dag[i].left] + " " + dag[i].op + " " + rep[dag[i].right]);
    }

    cout << "\nOPTIMIZED THREE-ADDRESS CODE\n";
    for (int i = 0; i < (int)optCode.size(); i++)
        cout << i + 1 << ". " << optCode[i] << '\n';

    cout << "\nOPTIMIZATION SUMMARY\n"
         << "Common subexpressions eliminated: " << commonCount << '\n'
         << "Original arithmetic operations:   " << origOps << '\n'
         << "Optimized arithmetic operations:  " << optCode.size() << '\n'
         << "Original instructions:            " << n << '\n'
         << "Optimized instructions:           " << optCode.size() << '\n';

    return 0;
}