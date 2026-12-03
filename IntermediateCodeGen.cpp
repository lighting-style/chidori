#include <bits/stdc++.h>
using namespace std;

struct Quadruple {
    string op, arg1, arg2, result;
};

struct Triple {
    string op, arg1, arg2;
};

string expression;
int pos = 0;
int tempCount = 0;
vector<string> TAC;
vector<Quadruple> quadruples;
vector<Triple> triples;
vector<int> indirectTriples;

// Skip whitespace in the expression.
void skipSpaces() {
    while (pos < (int)expression.size() &&
           isspace(static_cast<unsigned char>(expression[pos]))) {
        pos++;
    }
}

// Generate a new temporary variable.
string newTemp() {
    return "t" + to_string(++tempCount);
}

// Check whether a character is an arithmetic operator.
bool isOperator(char c) {
    return c == '+' || c == '-' ||
           c == '*' || c == '/' || c == '%';
}

string generateCode(string op, string arg1, string arg2) {
    string result = newTemp();

    // Three-Address Code
    TAC.push_back(result + " = " + arg1 + " " + op + " " + arg2);

    // Quadruples
    quadruples.push_back({op, arg1, arg2, result});

    // Triples
    // Temporary results are represented by instruction indices.
    auto convertToTripleOperand = [&](const string& operand) {
        if (operand.size() > 1 && operand[0] == 't') {
            bool isTemp = true;

            for (int i = 1; i < (int)operand.size(); i++) {
                if (!isdigit(static_cast<unsigned char>(operand[i]))) {
                    isTemp = false;
                    break;
                }
            }

            if (isTemp) {
                int index = stoi(operand.substr(1)) - 1;
                return "(" + to_string(index) + ")";
            }
        }
        return operand;
    };

    triples.push_back({op,convertToTripleOperand(arg1),convertToTripleOperand(arg2)});

    // Indirect Triples: pointer to the triple index.
    indirectTriples.push_back((int)triples.size() - 1);

    return result;
}

string parseExpression();
string parseTerm();
string parseFactor();

// Parse identifiers, numbers, and parenthesized expressions.
string parseFactor() {
    skipSpaces();

    if (pos >= (int)expression.size())
        throw runtime_error("Unexpected end of expression");

    // Parenthesized expression
    if (expression[pos] == '(') {
        pos++;
        string result = parseExpression();
        skipSpaces();

        if (pos >= (int)expression.size() ||
            expression[pos] != ')') {
            throw runtime_error("Missing closing parenthesis");
        }

        pos++;
        return result;
    }

    // Unary plus or minus
    if (expression[pos] == '+' || expression[pos] == '-') {
        char sign = expression[pos];
        pos++;

        string operand = parseFactor();

        if (sign == '+')
            return operand;

        return generateCode("-", "0", operand);
    }

    // Identifier or numeric constant
    if (isalnum(static_cast<unsigned char>(expression[pos])) || expression[pos] == '_') {

        string operand;

        // Identifier: letter or underscore followed by
        // letters, digits, or underscores.
        if (isalpha(static_cast<unsigned char>(expression[pos])) || expression[pos] == '_') {
            operand += expression[pos++];

            while (pos < (int)expression.size() && (isalnum(static_cast<unsigned char>(expression[pos])) || expression[pos] == '_')) {
                operand += expression[pos++];
            }
        } else {
            // Numeric constant
            while (pos < (int)expression.size() && isdigit(static_cast<unsigned char>(expression[pos]))) {
                operand += expression[pos++];
            }
        }

        return operand;
    }

    throw runtime_error(string("Unexpected character: ") + expression[pos]);
}

// Parse multiplication, division, and modulo.
string parseTerm() {
    string left = parseFactor();

    while (true) {
        skipSpaces();

        if (pos >= (int)expression.size() || (expression[pos] != '*' && expression[pos] != '/' && expression[pos] != '%')) {
            break;
        }

        string op(1, expression[pos++]);
        string right = parseFactor();
        left = generateCode(op, left, right);
    }

    return left;
}

// Parse addition and subtraction.
string parseExpression() {
    string left = parseTerm();

    while (true) {
        skipSpaces();

        if (pos >= (int)expression.size() || (expression[pos] != '+' && expression[pos] != '-')) {
            break;
        }

        string op(1, expression[pos++]);
        string right = parseTerm();
        left = generateCode(op, left, right);
    }

    return left;
}

void generateIntermediateCode() {
    pos = 0;
    tempCount = 0;
    TAC.clear();
    quadruples.clear();
    triples.clear();
    indirectTriples.clear();
    string finalResult = parseExpression();
    skipSpaces();

    if (pos != (int)expression.size())
        throw runtime_error(string("Unexpected character: ") + expression[pos]);

    cout << "\nFinal expression result: " << finalResult << '\n';
}

void printTAC() {
    cout << "\nTHREE-ADDRESS CODE (TAC)\n";

    for (const string& instruction : TAC)
        cout << instruction << '\n';

    if (TAC.empty())
        cout << "No arithmetic operations required.\n";
}

void printQuadruples() {
    cout << "\nQUADRUPLE TABLE\n";

    cout << left
         << setw(10) << "Index"
         << setw(12) << "Operator"
         << setw(12) << "Arg1"
         << setw(12) << "Arg2"
         << setw(12) << "Result" << '\n';

    for (int i = 0; i < (int)quadruples.size(); i++) {
        const auto& q = quadruples[i];

        cout << left
             << setw(10) << i
             << setw(12) << q.op
             << setw(12) << q.arg1
             << setw(12) << q.arg2
             << setw(12) << q.result << '\n';
    }

    if (quadruples.empty())
        cout << "No quadruples generated.\n";
}

void printTriples() {
    cout << "\nTRIPLE TABLE\n";

    cout << left
         << setw(10) << "Index"
         << setw(12) << "Operator"
         << setw(12) << "Arg1"
         << setw(12) << "Arg2" << '\n';

    for (int i = 0; i < (int)triples.size(); i++) {
        const auto& t = triples[i];

        cout << left
             << setw(10) << i
             << setw(12) << t.op
             << setw(12) << t.arg1
             << setw(12) << t.arg2 << '\n';
    }

    if (triples.empty())
        cout << "No triples generated.\n";
}

void printIndirectTriples() {
    cout << "\nINDIRECT TRIPLE TABLE\n";

    cout << left
         << setw(12) << "Pointer"
         << setw(15) << "Triple Index" << '\n';

    for (int i = 0; i < (int)indirectTriples.size(); i++) {
        cout << left
             << setw(12) << i
             << setw(15) << indirectTriples[i] << '\n';
    }

    if (indirectTriples.empty())
        cout << "No indirect triples generated.\n";
}

int main() {
    cout << "Enter an arithmetic expression: ";
    getline(cin, expression);

    if (expression.find_first_not_of(" \t\r\n") == string::npos) {
        cout << "Error: Expression is empty.\n";
        return 1;
    }

    cout << "\nInput Expression: " << expression << '\n';

    try {
        generateIntermediateCode();
        printTAC();
        printQuadruples();
        printTriples();
        printIndirectTriples();

        cout << "\nIntermediate code generated successfully.\n";
    }
    catch (const exception& e) {
        cout << "\nError: " << e.what() << '\n';
        return 1;
    }

    return 0;
}