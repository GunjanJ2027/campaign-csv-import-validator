#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

using namespace std;

// CSV parser that supports commas inside quoted fields and doubled quote escapes.
vector<string> parseCsvLine(const string& line) {
    vector<string> fields;
    string field;
    bool inQuotes = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char ch = line[i];
        if (ch == '"') {
            if (inQuotes && i + 1 < line.size() && line[i + 1] == '"') {
                field += '"';
                ++i;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (ch == ',' && !inQuotes) {
            fields.push_back(field);
            field.clear();
        } else {
            field += ch;
        }
    }
    fields.push_back(field);
    return fields;
}

string trim(const string& value) {
    size_t start = value.find_first_not_of(" \t\r\n");
    if (start == string::npos) return "";
    size_t end = value.find_last_not_of(" \t\r\n");
    return value.substr(start, end - start + 1);
}

string csvEscape(const string& value) {
    if (value.find_first_of(",\"\n\r") == string::npos) return value;
    string escaped = "\"";
    for (char ch : value) {
        if (ch == '"') escaped += "\"\"";
        else escaped += ch;
    }
    escaped += '"';
    return escaped;
}

bool isDigits(const string& value) {
    if (value.empty()) return false;
    for (char ch : value) if (!isdigit(static_cast<unsigned char>(ch))) return false;
    return true;
}

vector<string> validateRow(const unordered_map<string, string>& row,
                           unordered_set<string>& seenLeadIds) {
    vector<string> errors;
    const vector<string> required = {"lead_id", "campaign_id", "phone", "language", "consent", "priority"};
    for (const string& key : required) {
        auto it = row.find(key);
        if (it == row.end() || trim(it->second).empty()) errors.push_back("missing_" + key);
    }

    auto get = [&](const string& key) -> string {
        auto it = row.find(key);
        return it == row.end() ? "" : trim(it->second);
    };

    string leadId = get("lead_id");
    if (!leadId.empty()) {
        if (seenLeadIds.count(leadId)) errors.push_back("duplicate_lead_id");
        else seenLeadIds.insert(leadId);
    }

    string phone = get("phone");
    if (!phone.empty() && (!isDigits(phone) || phone.size() != 10))
        errors.push_back("phone_must_be_10_digits");

    string consent = get("consent");
    for (char& ch : consent) ch = static_cast<char>(toupper(static_cast<unsigned char>(ch)));
    if (!consent.empty() && consent != "YES" && consent != "NO")
        errors.push_back("consent_must_be_YES_or_NO");
    if (consent == "NO") errors.push_back("consent_not_granted_do_not_import");

    string priority = get("priority");
    if (!priority.empty()) {
        try {
            size_t used = 0;
            int value = stoi(priority, &used);
            if (used != priority.size() || value < 1 || value > 5)
                errors.push_back("priority_must_be_1_to_5");
        } catch (...) {
            errors.push_back("priority_must_be_1_to_5");
        }
    }
    return errors;
}

void writeCsvRow(ofstream& out, const vector<string>& fields) {
    for (size_t i = 0; i < fields.size(); ++i) {
        if (i) out << ',';
        out << csvEscape(fields[i]);
    }
    out << '\n';
}

int main(int argc, char* argv[]) {
    if (argc != 4) {
        cerr << "Usage: campaign_validator <input.csv> <accepted.csv> <rejected.csv>\n";
        return 1;
    }

    ifstream input(argv[1]);
    if (!input) {
        cerr << "Error: could not open input file: " << argv[1] << '\n';
        return 1;
    }

    string headerLine;
    if (!getline(input, headerLine)) {
        cerr << "Error: input file is empty.\n";
        return 1;
    }
    vector<string> headers = parseCsvLine(headerLine);
    unordered_map<string, size_t> indexes;
    for (size_t i = 0; i < headers.size(); ++i) indexes[trim(headers[i])] = i;

    const vector<string> requiredHeaders = {"lead_id", "campaign_id", "phone", "language", "consent", "priority"};
    for (const string& key : requiredHeaders) {
        if (!indexes.count(key)) {
            cerr << "Error: missing required column in header: " << key << '\n';
            return 1;
        }
    }

    ofstream accepted(argv[2]);
    ofstream rejected(argv[3]);
    if (!accepted || !rejected) {
        cerr << "Error: could not create output file(s).\n";
        return 1;
    }

    writeCsvRow(accepted, headers);
    vector<string> rejectedHeaders = {"source_row"};
    rejectedHeaders.insert(rejectedHeaders.end(), headers.begin(), headers.end());
    rejectedHeaders.push_back("validation_errors");
    writeCsvRow(rejected, rejectedHeaders);

    unordered_set<string> seenLeadIds;
    int acceptedCount = 0, rejectedCount = 0;
    string line;
    int sourceRow = 1;
    while (getline(input, line)) {
        ++sourceRow;
        vector<string> values = parseCsvLine(line);
        values.resize(headers.size());
        unordered_map<string, string> row;
        for (size_t i = 0; i < headers.size(); ++i) row[trim(headers[i])] = trim(values[i]);
        vector<string> errors = validateRow(row, seenLeadIds);

        if (errors.empty()) {
            writeCsvRow(accepted, values);
            ++acceptedCount;
        } else {
            vector<string> rejectedRow = {to_string(sourceRow)};
            rejectedRow.insert(rejectedRow.end(), values.begin(), values.end());
            string joined;
            for (size_t i = 0; i < errors.size(); ++i) {
                if (i) joined += ';';
                joined += errors[i];
            }
            rejectedRow.push_back(joined);
            writeCsvRow(rejected, rejectedRow);
            ++rejectedCount;
        }
    }

    cout << "Accepted rows: " << acceptedCount << "\n";
    cout << "Rejected rows: " << rejectedCount << "\n";
    cout << "Accepted file: " << argv[2] << "\n";
    cout << "Rejected file: " << argv[3] << "\n";
    return 0;
}
