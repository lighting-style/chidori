#include <iostream>
#include <vector>
#include <set>
#include <map>
#include <string>
#include <iomanip>
#include <algorithm>
using namespace std;

struct Production {
    char lhs;
    string rhs;
};

struct Item {
    int prod, dot;
    char lookahead;

    bool operator<(const Item& other) const {
        if (prod != other.prod) return prod < other.prod;
        if (dot != other.dot) return dot < other.dot;
        return lookahead < other.lookahead;
    }
};

vector<Production> P;
set<char> nonTerminals, terminals;
set<char> FIRST[128];

set<char> firstOfString(const string& s) {
    set<char> result;

    if (s.empty()) {
        result.insert('@');
        return result;
    }

    bool nullable = true;

    for (char c : s) {
        if (!nonTerminals.count(c)) {
            result.insert(c);
            nullable = false;
            break;
        }

        for (char x : FIRST[(unsigned char)c]) {
            if (x != '@')
                result.insert(x);
        }

        if (!FIRST[(unsigned char)c].count('@')) {
            nullable = false;
            break;
        }
    }

    if (nullable)
        result.insert('@');

    return result;
}

void computeFIRST() {
    bool changed = true;

    while (changed) {
        changed = false;

        for (auto p : P) {
            set<char> f = firstOfString(p.rhs);

            for (char c : f) {
                if (FIRST[(unsigned char)p.lhs].insert(c).second)
                    changed = true;
            }
        }
    }
}

set<Item> closure(set<Item> I) {
    bool changed = true;

    while (changed) {
        changed = false;
        set<Item> add;

        for (auto item : I) {
            Production p = P[item.prod];

            if (item.dot >= (int)p.rhs.size())
                continue;

            char B = p.rhs[item.dot];

            if (!nonTerminals.count(B))
                continue;

            string beta = p.rhs.substr(item.dot + 1);
            beta += item.lookahead;

            set<char> lookaheads = firstOfString(beta);

            for (int j = 0; j < (int)P.size(); j++) {
                if (P[j].lhs != B)
                    continue;

                for (char a : lookaheads) {
                    if (a == '@')
                        continue;

                    Item next = {j, 0, a};

                    if (!I.count(next))
                        add.insert(next);
                }
            }
        }

        for (auto x : add) {
            if (I.insert(x).second)
                changed = true;
        }
    }

    return I;
}

set<Item> goTo(const set<Item>& I, char X) {
    set<Item> J;

    for (auto item : I) {
        Production p = P[item.prod];

        if (item.dot < (int)p.rhs.size() &&
            p.rhs[item.dot] == X) {

            J.insert({
                item.prod,
                item.dot + 1,
                item.lookahead
            });
        }
    }

    if (J.empty())
        return J;

    return closure(J);
}

void printItemSet(const set<Item>& I, int state) {
    cout << "\nI" << state << ":\n";

    for (auto item : I) {
        Production p = P[item.prod];

        cout << "  " << p.lhs << " -> ";

        if (p.rhs.empty()) {
            cout << ".epsilon";
        }
        else {
            for (int i = 0; i <= (int)p.rhs.size(); i++) {
                if (i == item.dot)
                    cout << ".";

                if (i < (int)p.rhs.size())
                    cout << p.rhs[i];
            }
        }

        cout << ", " << item.lookahead << "\n";
    }
}

int main() {
    int n;

    cout << "Enter number of productions: ";
    cin >> n;

    vector<Production> original;

    cout << "Enter productions as: LHS RHS\n";
    cout << "Use @ for epsilon, e.g. A @\n";

    for (int i = 0; i < n; i++) {
        char lhs;
        string rhs;

        cin >> lhs >> rhs;

        if (rhs == "@")
            rhs = "";

        original.push_back({lhs, rhs});
        nonTerminals.insert(lhs);
    }

    char start = original[0].lhs;

    char augmented = 'Z';

    while (nonTerminals.count(augmented)) {
        augmented--;

        if (augmented < 'A') {
            cout << "No unused uppercase start symbol.\n";
            return 1;
        }
    }

    P.push_back({augmented, string(1, start)});

    for (auto p : original)
        P.push_back(p);

    for (auto p : P) {
        for (char c : p.rhs) {
            if (!nonTerminals.count(c))
                terminals.insert(c);
        }
    }

    terminals.insert('$');

    computeFIRST();

    cout << "\nFIRST sets:\n";

    for (char c : nonTerminals) {
        cout << "FIRST(" << c << ") = { ";

        for (char x : FIRST[(unsigned char)c]) {
            if (x == '@')
                cout << "epsilon ";
            else
                cout << x << " ";
        }

        cout << "}\n";
    }

    vector<set<Item>> states;
    map<set<Item>, int> stateId;
    map<pair<int, char>, int> transitions;

    set<Item> initial;

    initial.insert({0, 0, '$'});
    initial = closure(initial);

    states.push_back(initial);
    stateId[initial] = 0;

    for (int i = 0; i < (int)states.size(); i++) {

        for (char X : terminals) {
            if (X == '$')
                continue;

            set<Item> J = goTo(states[i], X);

            if (J.empty())
                continue;

            if (!stateId.count(J)) {
                int id = states.size();
                stateId[J] = id;
                states.push_back(J);
            }

            transitions[{i, X}] = stateId[J];
        }

        for (char X : nonTerminals) {
            set<Item> J = goTo(states[i], X);

            if (J.empty())
                continue;

            if (!stateId.count(J)) {
                int id = states.size();
                stateId[J] = id;
                states.push_back(J);
            }

            transitions[{i, X}] = stateId[J];
        }
    }

    cout << "\nCANONICAL LR(1) COLLECTION\n";

    for (int i = 0; i < (int)states.size(); i++)
        printItemSet(states[i], i);

    map<pair<int, char>, string> ACTION;
    map<pair<int, char>, int> GOTO;

    bool conflict = false;

    auto setAction = [&](int state, char symbol, string value) {
        pair<int, char> key = {state, symbol};

        if (ACTION.count(key) &&
            ACTION[key] != value) {

            cout << "Conflict in state "
                 << state
                 << " on symbol "
                 << symbol
                 << ": "
                 << ACTION[key]
                 << " / "
                 << value
                 << "\n";

            conflict = true;
        }
        else {
            ACTION[key] = value;
        }
    };

    for (int i = 0; i < (int)states.size(); i++) {

        for (auto item : states[i]) {

            Production p = P[item.prod];

            if (item.dot < (int)p.rhs.size()) {

                char X = p.rhs[item.dot];

                auto key = make_pair(i, X);

                if (terminals.count(X) &&
                    X != '$') {

                    if (transitions.count(key)) {
                        setAction(
                            i,
                            X,
                            "s" +
                            to_string(transitions[key])
                        );
                    }
                }
            }
            else {

                if (item.prod == 0 &&
                    item.lookahead == '$') {

                    setAction(i, '$', "acc");
                }
                else {

                    setAction(
                        i,
                        item.lookahead,
                        "r" +
                        to_string(item.prod)
                    );
                }
            }
        }
    }

    for (auto t : transitions) {

        int state = t.first.first;
        char X = t.first.second;
        int destination = t.second;

        if (nonTerminals.count(X)) {
            GOTO[{state, X}] = destination;
        }
    }

    cout << "\nACTION TABLE\n";

    cout << left << setw(8) << "State";

    for (char t : terminals)
        cout << setw(10) << t;

    cout << "\n";

    for (int i = 0; i < (int)states.size(); i++) {

        cout << left << setw(8) << i;

        for (char t : terminals) {

            auto key = make_pair(i, t);

            if (ACTION.count(key))
                cout << setw(10) << ACTION[key];
            else
                cout << setw(10) << "-";
        }

        cout << "\n";
    }

    cout << "\nGOTO TABLE\n";

    cout << left << setw(8) << "State";

    for (char nt : nonTerminals)
        cout << setw(10) << nt;

    cout << "\n";

    for (int i = 0; i < (int)states.size(); i++) {

        cout << left << setw(8) << i;

        for (char nt : nonTerminals) {

            auto key = make_pair(i, nt);

            if (GOTO.count(key))
                cout << setw(10) << GOTO[key];
            else
                cout << setw(10) << "-";
        }

        cout << "\n";
    }

    if (conflict) {
        cout << "\nGrammar is not LR(1).\n";
        return 0;
    }

    string input;

    cout << "\nEnter input string: ";
    cin >> input;

    input += '$';

    vector<int> st = {0};

    int pos = 0;

    cout << "\nPARSING STEPS\n";

    cout << left
         << setw(20) << "Stack(states)"
         << setw(20) << "Input"
         << "Action\n";

    while (true) {

        int state = st.back();
        char current = input[pos];

        auto key = make_pair(state, current);

        string stackText;

        for (int x : st)
            stackText += to_string(x) + " ";

        string remaining = input.substr(pos);

        if (!ACTION.count(key)) {

            cout << left
                 << setw(20) << stackText
                 << setw(20) << remaining
                 << "ERROR\n";

            cout << "\nString REJECTED.\n";
            break;
        }

        string action = ACTION[key];

        cout << left
             << setw(20) << stackText
             << setw(20) << remaining
             << action << "\n";

        if (action == "acc") {

            cout << "\nString ACCEPTED.\n";
            break;
        }

        if (action[0] == 's') {

            int nextState =
                stoi(action.substr(1));

            st.push_back(nextState);
            pos++;
        }

        else if (action[0] == 'r') {

            int r =
                stoi(action.substr(1));

            Production p = P[r];

            int len = p.rhs.size();

            for (int i = 0; i < len; i++) {
                if (st.empty()) {
                    cout << "Stack underflow.\n";
                    return 0;
                }

                st.pop_back();
            }

            auto g =
                GOTO.find({st.back(), p.lhs});

            if (g == GOTO.end()) {

                cout << "Missing GOTO entry. Rejected.\n";
                break;
            }

            st.push_back(g->second);

            cout << "  Reduce using "
                 << p.lhs
                 << " -> "
                 << (p.rhs.empty()
                        ? "epsilon"
                        : p.rhs)
                 << "\n";
        }
    }

    return 0;
}