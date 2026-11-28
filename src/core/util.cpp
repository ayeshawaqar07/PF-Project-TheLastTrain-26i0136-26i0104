#include "util.h"
#include <iostream>
#include <cstring>
#include <cctype>
using namespace std;

// Primitive helper utilities, clamping, and screen control

int clampInt(int val, int minVal, int maxVal) { //keeping within limits
    if (val < minVal) 
       return minVal;

    if (val > maxVal) 
        return maxVal;
    return val;
}

void trimWhitespace(char* str) { //remove white space at start and end
    if (str == nullptr) 
       return;

    int len = (int)strlen(str);
    int start = 0;

    while (start < len && isspace((unsigned char)str[start])) 
       start++;

    int end = len;

    while (end > start && isspace((unsigned char)str[end - 1])) 
       end--;

    int n = end - start;

    for (int i = 0; i < n; i++) 
       str[i] = str[start + i];

    str[n] = '\0';
}

bool stringEquals(const char* a, const char* b) {
    return strcmp(a, b) == 0;
}

void printHeader(const char* title) { //title print
    cout << "===========================================\n";
    cout << " " << title << "\n";
    cout << "===========================================\n";
}

void clearScreen() { 
    cout << "\033[2J\033[H";   // ANSI: clear screen, cursor to top-left
}

//text into an integer
bool parseInt(const char* text, int& out) {
    if (text == nullptr || text[0] == '\0') 
       return false;

    int i = 0;
    bool negative = false;

    if (text[0] == '-') {
         negative = true; i = 1; }

    if (text[i] == '\0') 
        return false;

    int value = 0, digits = 0;

    for (; text[i] != '\0'; i++) {

        if (!isdigit((unsigned char)text[i])) 
           return false;

        value = value * 10 + (text[i] - '0');
        digits++;

        if (digits > 9) 
          return false;
    }
    out = negative ? -value : value;
    return true;
}

// Appends the decimal text of value to dest (dest must first have space)
void appendInt(char* dest, int value) {
    char rev[16];
    int n = 0;
    bool negative = value < 0;

    if (negative) 
      value = -value;

    if (value == 0) 
       rev[n++] = '0';

    while (value > 0 && n < 14) { 
        rev[n++] = (char)('0' + value % 10); 
        value /= 10; }

    if (negative) 
       rev[n++] = '-';

    int len = (int)strlen(dest);

    for (int i = n - 1; i >= 0; i--) 
        dest[len++] = rev[i];

    dest[len] = '\0';
}

void toLowerText(char* str) {
    for (int i = 0; str[i] != '\0'; i++) 
         str[i] = (char)tolower((unsigned char)str[i]);
}

// Splits on whitespace stores the first maxWords words, returns the total word count.
int splitWords(const char* line, char words[][MAX_NAME_LEN], int maxWords) {
    int count = 0, i = 0;

    while (line[i] != '\0') {

        while (line[i] != '\0' && isspace((unsigned char)line[i])) 
           i++;

        if (line[i] == '\0') 
           break;

        int len = 0;

        while (line[i] != '\0' && !isspace((unsigned char)line[i])) {
            if (count < maxWords && len < MAX_NAME_LEN - 1) 
                words[count][len++] = line[i];

          i++;
        }

        if (count < maxWords) 
           words[count][len] = '\0';
        count++;
    }
    return count;
}

// "KEY: value"  ->  key, value (both trimmed). false if there is no ':'
bool readKeyValue(const char* line, char* key, char* value) {
    const char* colon = strchr(line, ':');

    if (colon == nullptr) 
       return false;

    int keyLen = (int)(colon - line);

    if (keyLen >= MAX_NAME_LEN) 
       keyLen = MAX_NAME_LEN - 1;

    for (int i = 0; i < keyLen; i++) 
       key[i] = line[i];

    key[keyLen] = '\0';
    strncpy(value, colon + 1, MAX_LINE_LEN - 1);
    value[MAX_LINE_LEN - 1] = '\0';
    trimWhitespace(key);
    trimWhitespace(value);
    return true;
}
