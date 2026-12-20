#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <cmath>
#include <iomanip>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX 1
#endif
#include <windows.h>
#endif

using namespace std;

struct ShipName {
    string name;
    double score;
};

bool isVowel(char c) {
    return c == 'a' || c == 'e' || c == 'i' ||
           c == 'o' || c == 'u' || c == 'y';
}

// Supports English letters A-Z. Everything else is removed.
string cleanName(const string& input) {
    string result;
    for (char c : input) {
        if (c >= 'A' && c <= 'Z') {
            result += static_cast<char>(c - 'A' + 'a');
        } else if (c >= 'a' && c <= 'z') {
            result += c;
        }
    }
    return result;
}

string capitalize(string word) {
    if (!word.empty() && word[0] >= 'a' && word[0] <= 'z') {
        word[0] = static_cast<char>(word[0] - 'a' + 'A');
    }
    return word;
}

int longestRun(const string& word, bool vowels) {
    int longest = 0, current = 0;
    for (char c : word) {
        if (isVowel(c) == vowels) {
            current++;
            longest = max(longest, current);
        } else {
            current = 0;
        }
    }
    return longest;
}

int vowelGroups(const string& word) {
    int groups = 0;
    bool previousWasVowel = false;
    for (char c : word) {
        bool currentIsVowel = isVowel(c);
        if (currentIsVowel && !previousWasVowel) groups++;
        previousWasVowel = currentIsVowel;
    }
    return groups;
}

// Number of leading consonants
size_t onsetLength(const string& word) {
    size_t i = 0;
    while (i < word.size() && !isVowel(word[i])) i++;
    return i;
}

double scoreCandidate(
    const string& candidate,
    const string& prefix,
    const string& suffix,
    const string& firstName,
    const string& secondName
) {
    double score = 40.0;

    double firstKept  = static_cast<double>(prefix.size()) / firstName.size();
    double secondKept = static_cast<double>(suffix.size()) / secondName.size();

    // ---- Strong patterns (test data trained + iteration) ----

    // 1. Onset swap: first name's opening consonants + second name from its first vowel.
    size_t onset1 = onsetLength(firstName);
    size_t onset2 = onsetLength(secondName);
    bool onsetSwap = onset1 > 0 &&
                     prefix.size() == onset1 &&
                     suffix.size() == secondName.size() - onset2 &&
                     onset2 < secondName.size();
    if (onsetSwap) {
        score += 26.0;
        if (suffix.front() == 'y') score -= 24.0;
    }

    // 2. A whole second name that starts with a vowel glues on cleanly behind a consonant-ending chunk
    bool wholeVowelSuffix = suffix == secondName &&
                            isVowel(secondName.front()) &&
                            !isVowel(prefix.back()) &&
                            prefix.size() < firstName.size();
    if (wholeVowelSuffix) {
        score += 26.0;
    }

    // 3. Shared sound at the seam: Reward when the prefix and the suffix both contain the same consonant pair so the name feels like a merge of both
    if (prefix.size() >= 2 && suffix.size() >= 2) {
        for (size_t i = 0; i + 1 < prefix.size(); i++) {
            if (isVowel(prefix[i]) || isVowel(prefix[i + 1])) continue;
            if (suffix.find(prefix.substr(i, 2)) != string::npos) {
                score += 16.0;
                break;
            }
        }
    }

    // 4. Vowel-digraph prefix then consonant-led suffix: Only when the second name opens with a vowel that gets replaced
    size_t leadVowels = 0;
    while (leadVowels < secondName.size() && isVowel(secondName[leadVowels])) leadVowels++;
    if (prefix.size() >= 2 && prefix.size() < firstName.size() &&
        isVowel(prefix.back()) && isVowel(prefix[prefix.size() - 2]) &&
        !isVowel(suffix.front()) && leadVowels > 0 &&
        suffix.size() == secondName.size() - leadVowels) {
        score += 30.0;
    }

    // Prefix ends with the cluster the other name starts with, so the shared sound is only said once
    if (prefix.size() >= 3 && prefix.size() < firstName.size() &&
        suffix.size() >= 2 && suffix.size() < secondName.size() &&
        !isVowel(suffix.front())) {
        string tail = prefix.substr(prefix.size() - 2);
        if (!isVowel(tail[0]) && !isVowel(tail[1]) &&
            secondName.compare(0, 2, tail) == 0) {
            score += 22.0;
        }
    }

    // ---- General preferences ----

    // Balanced contribution
    double balance = 1.0 - abs(static_cast<double>(prefix.size()) -
                               static_cast<double>(suffix.size())) /
                               candidate.size();
    score += 6.0 * balance;

    score += 5.0 * max(0.0, 1.0 - abs(firstKept - 0.55));
    score += 5.0 * max(0.0, 1.0 - abs(secondKept - 0.55));

    // Compactness
    double targetLength = (firstName.size() + secondName.size()) * 0.55;
    score -= 1.0 * abs(static_cast<double>(candidate.size()) - targetLength);

    // A one-letter piece is fine if it is the onset swap, otherwise penalize
    if (!onsetSwap) {
        if (prefix.size() == 1 && firstName.size() > 2) score -= 14.0;
        if (suffix.size() == 1 && secondName.size() > 2) score -= 14.0;
    }

    // Full concatenations / unchanged names are dull
    if (prefix == firstName) score -= 10.0;
    if (suffix == secondName && prefix == firstName) score -= 10.0;

    // Cut after consonant, before a vowel
    if (prefix.size() < firstName.size()) {
        char lastKept = prefix.back();
        char firstRemoved = firstName[prefix.size()];
        if (!isVowel(lastKept) && isVowel(firstRemoved)) score += 5.0;
    }

    // Suffix starting with a consonant right after a vowel
    size_t suffixStart = secondName.size() - suffix.size();
    if (suffixStart > 0) {
        char previous = secondName[suffixStart - 1];
        if (isVowel(previous) && !isVowel(suffix.front())) score += 4.0;
    }

    if (isVowel(prefix.back()) != isVowel(suffix.front())) score += 2.0;

    int consonantRun = longestRun(candidate, false);
    int vowelRun = longestRun(candidate, true);
    if (consonantRun > 3) score -= 9.0 * (consonantRun - 3);
    if (vowelRun > 2) score -= 7.0 * (vowelRun - 2);

    // Rhythm: 2-3 vowel groups is ideal.
    int groups = vowelGroups(candidate);
    if (groups == 2) score += 5.0;
    else if (groups == 3) score += 3.0;
    else if (groups == 1) score -= 2.0;
    else score -= 6.0;

    // Repeated letter at the join, or triple letters.
    if (prefix.back() == suffix.front()) score -= 6.0;
    for (size_t i = 2; i < candidate.size(); i++) {
        if (candidate[i] == candidate[i - 1] && candidate[i] == candidate[i - 2]) {
            score -= 15.0;
        }
    }

    if (candidate == firstName || candidate == secondName) score -= 25.0;

    return clamp(score, 0.0, 100.0);
}

void addCandidate(const string& candidate, double score, vector<ShipName>& results) {
    string displayName = capitalize(candidate);
    for (ShipName& existing : results) {
        if (existing.name == displayName) {
            existing.score = max(existing.score, score);
            return;
        }
    }
    results.push_back({displayName, score});
}

void generateDirection(const string& firstName, const string& secondName,
                       vector<ShipName>& results) {
    for (size_t i = 1; i <= firstName.size(); i++) {
        for (size_t j = 0; j < secondName.size(); j++) {
            string prefix = firstName.substr(0, i);
            string suffix = secondName.substr(j);
            string candidate = prefix + suffix;
            if (candidate.size() < 3) continue;
            double score = scoreCandidate(candidate, prefix, suffix, firstName, secondName);
            addCandidate(candidate, score, results);
        }
    }
}

vector<ShipName> generateShipNames(const string& rawName1, const string& rawName2) {
    string name1 = cleanName(rawName1);
    string name2 = cleanName(rawName2);
    vector<ShipName> results;
    if (name1.empty() || name2.empty()) return results;

    generateDirection(name1, name2, results);
    generateDirection(name2, name1, results);

    sort(results.begin(), results.end(),
        [](const ShipName& a, const ShipName& b) {
            if (a.score != b.score) return a.score > b.score;
            return a.name < b.name;
        });
    return results;
}

void printResults(const vector<ShipName>& results, size_t limit) {
    if (results.empty()) {
        cout << "Please enter two names containing letters A-Z.\n";
        return;
    }
    const string star = "\xE2\x98\x85";
    cout << fixed << setprecision(1);
    for (size_t i = 0; i < min(limit, results.size()); i++) {
        cout << star << " " << results[i].score << " " << results[i].name << "\n";
    }
}

#ifndef SHIPFORGE_TEST
// loop: main
int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    string name1, name2;
    cout << "=============================\n";
    cout << "        SHIPFORGE!\n";
    cout << "=============================\n";
    cout << "Enter names...\n\n";
    cout << "Male: ";
    if (!getline(cin, name1)) return 0;
    cout << "Female: ";
    if (!getline(cin, name2)) return 0;
    cout << "\n";
    printResults(generateShipNames(name1, name2), 10);
    cout << "\nPress Enter to exit...";
    cin.get();
    return 0;
}
#endif