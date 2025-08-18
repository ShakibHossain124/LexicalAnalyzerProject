#include <stdio.h>

#define MAX_SYM 256
#define MAX_ERR 256
#define MAX_TOK 1000

// Helper functions

int myStrlen(const char s[])
{
    int i = 0;
    while (s[i] != '\0')
        i++;
    return i;
}

int myStrcmp(const char a[], const char b[])
{
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (a[i] != b[i])
            return a[i] - b[i];
        i++;
    }
    return a[i] - b[i];
}

void myStrcpy(char d[], const char s[])
{
    int i = 0;
    while (s[i] != '\0') {
        d[i] = s[i];
        i++;
    }
    d[i] = '\0';
}

int isLetter(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

int isDigit(char c)
{
    return (c >= '0' && c <= '9');
}

int isUnderscore(char c)
{
    return c == '_';
}

int isAlnumUnd(char c)
{
    return isLetter(c) || isDigit(c) || isUnderscore(c);
}

int isSpace(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}


// DFA-based variable validation
int isValidVarByDFA(const char id[]){
    int st=0;
    for(int i=0; id[i]!='\0'; i++){
        char c=id[i];
        switch(st){
            case 0: if(c=='v') st=1; else return 0; break;
            case 1: if(c=='a') st=2; else return 0; break;
            case 2: if(c=='r') st=3; else return 0; break;
            case 3: if(c=='_') st=4; else return 0; break;
            case 4: if(isAlnumUnd(c)) st=5; else return 0; break;
            case 5: if(isAlnumUnd(c)) st=5; else return 0; break;
        }
    }
    return st==5;
}

// Data structures
struct Symbol { char name[64]; char type[12]; };
struct Error  { int line; char msg[128]; };
struct Token  { char type[20]; char lexeme[128]; int line; };

// Global tables
struct Symbol SYM[MAX_SYM]; int SYMC = 0;
struct Error  ERR[MAX_ERR]; int ERRC = 0;
struct Token  TOK[MAX_TOK]; int TOKC = 0;

// Table management
int isDeclared(const char name[]) {
    for(int i=0; i<SYMC; i++)
        if(myStrcmp(SYM[i].name, name) == 0)
            return 1;
    return 0;
}

void addError(int line, const char* msg) {
    if(ERRC < MAX_ERR) {
        ERR[ERRC].line = line;
        myStrcpy(ERR[ERRC].msg, msg);
        ERRC++;
    }
}

void addSymbol(const char* name, const char* type, int line) {
    if(!isValidVarByDFA(name)) {
        addError(line, "Invalid variable name (must be var_[A-Za-z0-9_]+)");
        return;
    }
    if(isDeclared(name)) {
        addError(line, "Variable already declared");
        return;
    }
    if(SYMC < MAX_SYM) {
        myStrcpy(SYM[SYMC].name, name);
        myStrcpy(SYM[SYMC].type, type);
        SYMC++;
    }
}

// File processing
int skipSpaces(FILE* fp, int *line) {
    int c;
    while((c = fgetc(fp)) != EOF) {
        if(c == '\n') (*line)++;
        if(!isSpace(c)) { ungetc(c, fp); return 1; }
    }
    return 0;
}

int readIdent(FILE* fp, char out[], int max) {
    int c, n = 0;
    while((c = fgetc(fp)) != EOF) {
        if(!isAlnumUnd(c)) { ungetc(c, fp); break; }
        if(n < max-1) out[n++] = (char)c;
    }
    out[n] = '\0';
    return n;
}

void tokenize(FILE* fp, int* line) {
    int c;
    while(skipSpaces(fp, line)) {
        c = fgetc(fp);
        if(c == EOF) break;

        // Handle comments
        if(c == '/') {
            int next = fgetc(fp);
            if(next == '/') {
                while((c = fgetc(fp)) != '\n' && c != EOF);
                if(c == '\n') (*line)++;
                continue;
            } else {
                ungetc(next, fp);
            }
        }

        // Token classification
        if(isLetter(c)) {
            ungetc(c, fp);
            char buffer[128];
            readIdent(fp, buffer, sizeof(buffer));

            myStrcpy(TOK[TOKC].lexeme, buffer);
            if(myStrcmp(buffer, "num") == 0 || myStrcmp(buffer, "word") == 0) {
                myStrcpy(TOK[TOKC].type, "KEYWORD");
            } else {
                myStrcpy(TOK[TOKC].type, "IDENTIFIER");
            }
            TOK[TOKC].line = *line;
            TOKC++;
        }
        else if(c == ',' || c == ';') {
            TOK[TOKC].lexeme[0] = c;
            TOK[TOKC].lexeme[1] = '\0';
            myStrcpy(TOK[TOKC].type, "SEPARATOR");
            TOK[TOKC].line = *line;
            TOKC++;
        }
        else if(isDigit(c)) {
            ungetc(c, fp);
            char buffer[128];
            int i = 0;
            while((c = fgetc(fp)) != EOF && isDigit(c)) {
                if(i < sizeof(buffer)-1) buffer[i++] = c;
            }
            buffer[i] = '\0';
            ungetc(c, fp);

            myStrcpy(TOK[TOKC].lexeme, buffer);
            myStrcpy(TOK[TOKC].type, "NUMBER");
            TOK[TOKC].line = *line;
            TOKC++;
        }
        else {
            TOK[TOKC].lexeme[0] = c;
            TOK[TOKC].lexeme[1] = '\0';
            myStrcpy(TOK[TOKC].type, "OPERATOR");
            TOK[TOKC].line = *line;
            TOKC++;
        }
    }
}

void parseTokens() {
    char currentType[12];
    int state = 0;

    for(int i = 0; i < TOKC; i++) {
        switch(state) {
            case 0: // Expect type keyword
                if(myStrcmp(TOK[i].type, "KEYWORD") == 0) {
                    if(myStrcmp(TOK[i].lexeme, "num") == 0)
                        myStrcpy(currentType, "int");
                    else if(myStrcmp(TOK[i].lexeme, "word") == 0)
                        myStrcpy(currentType, "string");
                    state = 1;
                }
                break;

            case 1: // Expect identifier
                if(myStrcmp(TOK[i].type, "IDENTIFIER") == 0) {
                    addSymbol(TOK[i].lexeme, currentType, TOK[i].line);
                    state = 2;
                } else {
                    addError(TOK[i].line, "Expected identifier after type");
                    state = 0;
                }
                break;

            case 2: // Expect separator
                if(TOK[i].lexeme[0] == ',') {
                    state = 1;
                } else if(TOK[i].lexeme[0] == ';') {
                    state = 0;
                } else {
                    addError(TOK[i].line, "Expected ',' or ';'");
                    state = 0;
                }
                break;
        }
    }
}

// File output functions
void writeTokens(const char* fname) {
    FILE* fp = fopen(fname, "w");
    if(!fp) return;

    fprintf(fp, "--- Token List ---\n");
    fprintf(fp, "%-10s %-15s %s\n", "Line", "Type", "Lexeme");
    for(int i=0; i<TOKC; i++) {
        fprintf(fp, "%-10d %-15s %s\n", TOK[i].line, TOK[i].type, TOK[i].lexeme);
    }
    fclose(fp);
}

void writeSymbolTable(const char* fname) {
    FILE* fp = fopen(fname, "w");
    if(!fp) return;

    fprintf(fp, "--- Symbol Table ---\n");
    fprintf(fp, "%-20s %s\n", "Name", "Type");
    for(int i=0; i<SYMC; i++) {
        fprintf(fp, "%-20s %s\n", SYM[i].name, SYM[i].type);
    }
    fclose(fp);
}

void writeErrorTable(const char* fname) {
    FILE* fp = fopen(fname, "w");
    if(!fp) return;

    fprintf(fp, "--- Error Table ---\n");
    for(int i=0; i<ERRC; i++) {
        fprintf(fp, "Line %d: %s\n", ERR[i].line, ERR[i].msg);
    }
    fclose(fp);
}

// Main driver
int main(int argc, char** argv) {
    const char* fname = "program.txt";
    if(argc >= 2) fname = argv[1];

    FILE* fp = fopen(fname, "r");
    if(!fp) {
        printf("Could not open %s\n", fname);
        return 1;
    }

    int line = 1;
    tokenize(fp, &line);
    fclose(fp);

    parseTokens();

    writeTokens("tokens.txt");
    writeSymbolTable("symbol_table.txt");
    writeErrorTable("error_table.txt");

    return 0;
}
