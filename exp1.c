#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_TOKEN_LEN 256

const char *keywords[] = {
    "auto", "break", "case", "char", "const", "continue", "default", "do",
    "double", "else", "enum", "extern", "float", "for", "goto", "if",
    "int", "long", "register", "return", "short", "signed", "sizeof", "static",
    "struct", "switch", "typedef", "union", "unsigned", "void", "volatile", "while"
};

int isKeyword(const char *str) {
    int count = sizeof(keywords) / sizeof(keywords[0]);
    for (int i = 0; i < count; i++) {
        if (strcmp(str, keywords[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

int isDelimiter(char ch) {
    return (ch == ';' || ch == ',' || ch == '(' || ch == ')' ||
            ch == '{' || ch == '}' || ch == '[' || ch == ']' ||
            ch == ':' || ch == '?' || ch == '.');
}

int isOperatorStart(char ch) {
    return (ch == '+' || ch == '-' || ch == '*' || ch == '/' ||
            ch == '%' || ch == '=' || ch == '!' || ch == '<' ||
            ch == '>' || ch == '&' || ch == '|' || ch == '^' || ch == '~');
}

int isTwoCharOperator(char first, char second) {
    const char *twoCharOps[] = {
        "==", "!=", "<=", ">=", "&&", "||", "++", "--",
        "+=", "-=", "*=", "/=", "%=", "<<", ">>", "->"
    };
    int count = sizeof(twoCharOps) / sizeof(twoCharOps[0]);
    for (int i = 0; i < count; i++) {
        if (twoCharOps[i][0] == first && twoCharOps[i][1] == second) {
            return 1;
        }
    }
    return 0;
}

void analyzeFile(FILE *fp) {
    int ch, next;
    char buffer[MAX_TOKEN_LEN];

    printf("%-22s | %s\n", "TOKEN TYPE", "LEXEME");
    printf("-----------------------+-------------------------\n");

    while ((ch = fgetc(fp)) != EOF) {
        /* 1. Ignore redundant spaces, tabs, and newlines */
        if (isspace(ch)) {
            continue;
        }

        /* 2. Handle comments and division operators */
        if (ch == '/') {
            next = fgetc(fp);
            if (next == '/') {
                /* Single-line comment: skip until newline */
                while ((ch = fgetc(fp)) != EOF && ch != '\n');
                continue;
            } else if (next == '*') {
                /* Multi-line comment: skip until closing */
                int prev = 0;
                while ((ch = fgetc(fp)) != EOF) {
                    if (prev == '*' && ch == '/') {
                        break;
                    }
                    prev = ch;
                }
                continue;
            } else if (next == '=') {
                printf("%-22s | /=\n", "Operator");
                continue;
            } else {
                if (next != EOF) ungetc(next, fp);
                printf("%-22s | /\n", "Operator");
                continue;
            }
        }

        /* 3. Preprocessor directives */
        if (ch == '#') {
            int i = 0;
            buffer[i++] = (char)ch;
            while ((ch = fgetc(fp)) != EOF && ch != '\n') {
                if (i < MAX_TOKEN_LEN - 1) buffer[i++] = (char)ch;
            }
            buffer[i] = '\0';
            printf("%-22s | %s\n", "Preprocessor", buffer);
            continue;
        }

        /* 4. String literals */
        if (ch == '"') {
            int i = 0;
            buffer[i++] = '"';
            while ((ch = fgetc(fp)) != EOF && ch != '"') {
                if (ch == '\\') {
                    if (i < MAX_TOKEN_LEN - 1) buffer[i++] = (char)ch;
                    ch = fgetc(fp);
                    if (ch == EOF) break;
                }
                if (i < MAX_TOKEN_LEN - 1) buffer[i++] = (char)ch;
            }
            if (ch == '"' && i < MAX_TOKEN_LEN - 1) buffer[i++] = '"';
            buffer[i] = '\0';
            printf("%-22s | %s\n", "String Literal", buffer);
            continue;
        }

        /* 5. Character literals */
        if (ch == '\'') {
            int i = 0;
            buffer[i++] = '\'';
            while ((ch = fgetc(fp)) != EOF && ch != '\'') {
                if (ch == '\\') {
                    if (i < MAX_TOKEN_LEN - 1) buffer[i++] = (char)ch;
                    ch = fgetc(fp);
                    if (ch == EOF) break;
                }
                if (i < MAX_TOKEN_LEN - 1) buffer[i++] = (char)ch;
            }
            if (ch == '\'' && i < MAX_TOKEN_LEN - 1) buffer[i++] = '\'';
            buffer[i] = '\0';
            printf("%-22s | %s\n", "Char Literal", buffer);
            continue;
        }

        /* 6. Identifiers and Keywords */
        if (isalpha(ch) || ch == '_') {
            int i = 0;
            buffer[i++] = (char)ch;
            while ((ch = fgetc(fp)) != EOF && (isalnum(ch) || ch == '_')) {
                if (i < MAX_TOKEN_LEN - 1) buffer[i++] = (char)ch;
            }
            if (ch != EOF) ungetc(ch, fp);
            buffer[i] = '\0';

            if (isKeyword(buffer)) {
                printf("%-22s | %s\n", "Keyword", buffer);
            } else {
                printf("%-22s | %s\n", "Identifier", buffer);
            }
            continue;
        }

        /* 7. Numeric Constants (Integers and Floats) */
        if (isdigit(ch)) {
            int i = 0, isFloat = 0;
            buffer[i++] = (char)ch;
            while ((ch = fgetc(fp)) != EOF && (isdigit(ch) || (ch == '.' && !isFloat))) {
                if (ch == '.') isFloat = 1;
                if (i < MAX_TOKEN_LEN - 1) buffer[i++] = (char)ch;
            }
            if (ch != EOF) ungetc(ch, fp);
            buffer[i] = '\0';

            printf("%-22s | %s\n", isFloat ? "Float Constant" : "Integer Constant", buffer);
            continue;
        }

        /* 8. Operators (Single and Double Character) */
        if (isOperatorStart((char)ch)) {
            next = fgetc(fp);
            if (next != EOF && isTwoCharOperator((char)ch, (char)next)) {
                printf("%-22s | %c%c\n", "Operator", ch, next);
            } else {
                if (next != EOF) ungetc(next, fp);
                printf("%-22s | %c\n", "Operator", ch);
            }
            continue;
        }

        /* 9. Special Symbols / Delimiters */
        if (isDelimiter((char)ch)) {
            printf("%-22s | %c\n", "Special Symbol", ch);
            continue;
        }

        /* 10. Unrecognized Characters */
        printf("%-22s | %c\n", "Unknown Token", ch);
    }
}

int main(int argc, char *argv[]) {
    const char *filename = (argc > 1) ? argv[1] : "input.c";
    FILE *fp = fopen(filename, "r");

    if (!fp) {
        fprintf(stderr, "Error: Could not open file '%s'\n", filename);
        return 1;
    }

    analyzeFile(fp);
    fclose(fp);
    return 0;
}

