#ifndef UTIL_H
#define UTIL_H

#include "config.h"

// Helper utilities for clamping, string comparisons and handling, and screen control
int  clampInt(int val, int minVal, int maxVal);
void trimWhitespace(char* str);
bool stringEquals(const char* a, const char* b);
void printHeader(const char* title);
void clearScreen();

bool parseInt(const char* text, int& out); //Converts text into a number
void appendInt(char* dest, int value);  //Adds a number to text
void toLowerText(char* str);   //Converts ucase text to lowercase
int  splitWords(const char* line, char words[][MAX_NAME_LEN], int maxWords);  //separates a sentence into words
bool readKeyValue(const char* line, char* key, char* value);  //Separates a key and its value

#endif // UTIL_H
