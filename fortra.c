#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// --- Lexer and Tokens ---

// A simple enumeration for our token types
typedef enum
{
    TOKEN_INTEGER,
    TOKEN_REAL,
    TOKEN_WRITE,
    TOKEN_STOP,
    TOKEN_IF,
    TOKEN_THEN,
    TOKEN_ENDIF,
    TOKEN_IDENTIFIER,
    TOKEN_NUMBER,
    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_COMMA,
    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_ASSIGN,
    TOKEN_EQUAL,     // For '=='
    TOKEN_LESS_THAN, // For '<'
    TOKEN_END_OF_FILE,
    TOKEN_UNKNOWN
} TokenType;

// A structure to represent a token
typedef struct
{
    TokenType type;
    char value[256];
} Token;

// A simple buffer to hold our source code
char *source_code;
int source_pos = 0;
int line_number = 1;

// Function to get the next character from the source code
char next_char()
{
    if (source_code[source_pos] == '\n')
    {
        line_number++;
    }
    return source_code[source_pos++];
}

// Function to peek at the next character without advancing the position
char peek_char()
{
    return source_code[source_pos];
}

// Function to skip whitespace characters
void skip_whitespace()
{
    while (isspace(peek_char()))
    {
        next_char();
    }
}

// Function to get the next token from the source code
Token get_next_token()
{
    skip_whitespace();

    char current_char = peek_char();
    Token token;

    // Check for end of file
    if (current_char == '\0')
    {
        token.type = TOKEN_END_OF_FILE;
        strcpy(token.value, "EOF");
        return token;
    }

    // Check for identifiers and keywords
    if (isalpha(current_char))
    {
        char buffer[256] = "";
        int i = 0;

        while (isalnum(peek_char()) && i < 255)
        {
            buffer[i++] = next_char();
        }
        buffer[i] = '\0';

        // Convert to uppercase for case-insensitive matching (common in Fortran)
        for (int j = 0; j < i; j++)
        {
            buffer[j] = toupper(buffer[j]);
        }

        // Check if the identifier is a keyword
        if (strcmp(buffer, "INTEGER") == 0)
        {
            token.type = TOKEN_INTEGER;
        }
        else if (strcmp(buffer, "REAL") == 0)
        {
            token.type = TOKEN_REAL;
        }
        else if (strcmp(buffer, "WRITE") == 0)
        {
            token.type = TOKEN_WRITE;
        }
        else if (strcmp(buffer, "STOP") == 0)
        {
            token.type = TOKEN_STOP;
        }
        else if (strcmp(buffer, "IF") == 0)
        {
            token.type = TOKEN_IF;
        }
        else if (strcmp(buffer, "THEN") == 0)
        {
            token.type = TOKEN_THEN;
        }
        else if (strcmp(buffer, "ENDIF") == 0)
        {
            token.type = TOKEN_ENDIF;
        }
        else
        {
            token.type = TOKEN_IDENTIFIER;
        }

        strcpy(token.value, buffer);
        return token;
    }

    // Check for numbers
    if (isdigit(current_char))
    {
        char buffer[256] = "";
        int i = 0;
        while (isdigit(peek_char()) && i < 255)
        {
            buffer[i++] = next_char();
        }
        buffer[i] = '\0';
        token.type = TOKEN_NUMBER;
        strcpy(token.value, buffer);
        return token;
    }

    // Check for single or multi-character tokens
    next_char(); // Consume the character
    switch (current_char)
    {
    case '(':
        token.type = TOKEN_LPAREN;
        strcpy(token.value, "(");
        break;
    case ')':
        token.type = TOKEN_RPAREN;
        strcpy(token.value, ")");
        break;
    case ',':
        token.type = TOKEN_COMMA;
        strcpy(token.value, ",");
        break;
    case '+':
        token.type = TOKEN_PLUS;
        strcpy(token.value, "+");
        break;
    case '-':
        token.type = TOKEN_MINUS;
        strcpy(token.value, "-");
        break;
    case '=':
        if (peek_char() == '=')
        {
            next_char(); // Consume second '='
            token.type = TOKEN_EQUAL;
            strcpy(token.value, "==");
        }
        else
        {
            token.type = TOKEN_ASSIGN;
            strcpy(token.value, "=");
        }
        break;
    case '<':
        token.type = TOKEN_LESS_THAN;
        strcpy(token.value, "<");
        break;
    case '*':
        token.type = TOKEN_UNKNOWN;
        strcpy(token.value, "*");
        break;
    default:
        token.type = TOKEN_UNKNOWN;
        token.value[0] = current_char;
        token.value[1] = '\0';
        break;
    }

    return token;
}

// --- Symbol Table ---

typedef struct
{
    char name[256];
    TokenType type;
    int value; // Stores the value of integer variables
} Symbol;

Symbol symbol_table[100];
int st_count = 0;

void add_symbol(const char *name, TokenType type)
{
    if (st_count >= 100)
    {
        fprintf(stderr, "Error on line %d: Symbol table overflow.\n", line_number);
        exit(1);
    }
    for (int i = 0; i < st_count; i++)
    {
        if (strcmp(symbol_table[i].name, name) == 0)
        {
            fprintf(stderr, "Error on line %d: Variable '%s' already declared.\n", line_number, name);
            exit(1);
        }
    }
    strcpy(symbol_table[st_count].name, name);
    symbol_table[st_count].type = type;
    st_count++;
}

int get_symbol_index(const char *name)
{
    for (int i = 0; i < st_count; i++)
    {
        if (strcmp(symbol_table[i].name, name) == 0)
        {
            return i;
        }
    }
    fprintf(stderr, "Error on line %d: Variable '%s' not declared.\n", line_number, name);
    exit(1);
}

// --- Parser and Intermediate Code Generation ---

typedef enum
{
    INSTR_DECLARE,
    INSTR_ASSIGN,
    INSTR_ADD,
    INSTR_SUB,
    INSTR_JUMP_IF_FALSE,
    INSTR_JUMP,
    INSTR_WRITE_VAL,
    INSTR_WRITE_VAR,
    INSTR_STOP
} InstructionType;

typedef struct
{
    InstructionType type;
    char operand1[256];
    char operand2[256];
    char result[256];
} IntermediateCode;

IntermediateCode intermediate_code[100];
int ic_count = 0;

// Current token being processed by the parser
Token current_token;

// Function to move to the next token
void consume()
{
    current_token = get_next_token();
}

// Function to check if the current token matches a given type
void match(TokenType type)
{
    if (current_token.type == type)
    {
        consume();
    }
    else
    {
        fprintf(stderr, "Syntax Error on line %d: Expected token type %d, but got %d ('%s')\n", line_number, type, current_token.type, current_token.value);
        exit(1);
    }
}

// Forward declarations
void parse_statement();
void parse_expression();
void parse_term();

// Parser function for a variable declaration (e.g., INTEGER x)
void parse_declaration()
{
    TokenType var_type = current_token.type;
    match(var_type);

    char name[256];
    strcpy(name, current_token.value);

    // Add variable to the symbol table
    add_symbol(name, var_type);
    match(TOKEN_IDENTIFIER);

    // Generate a DECLARE instruction
    intermediate_code[ic_count].type = INSTR_DECLARE;
    strcpy(intermediate_code[ic_count].operand1, (var_type == TOKEN_INTEGER) ? "INTEGER" : "REAL");
    strcpy(intermediate_code[ic_count].operand2, name);
    ic_count++;

    // Handle comma-separated list of variables
    while (current_token.type == TOKEN_COMMA)
    {
        match(TOKEN_COMMA);
        strcpy(name, current_token.value);

        // Add subsequent variables to the symbol table
        add_symbol(name, var_type);
        match(TOKEN_IDENTIFIER);

        // Generate DECLARE for subsequent variables
        intermediate_code[ic_count].type = INSTR_DECLARE;
        strcpy(intermediate_code[ic_count].operand1, (var_type == TOKEN_INTEGER) ? "INTEGER" : "REAL");
        strcpy(intermediate_code[ic_count].operand2, name);
        ic_count++;
    }
}

// Parser function for an assignment statement (e.g., x = 5 + y)
void parse_assignment()
{
    char var_name[256];
    strcpy(var_name, current_token.value);

    // Check if variable is declared
    int var_index = get_symbol_index(var_name);

    match(TOKEN_IDENTIFIER);
    match(TOKEN_ASSIGN);

    // Parse the expression on the right-hand side
    parse_expression();

    // Generate an ASSIGN instruction
    intermediate_code[ic_count].type = INSTR_ASSIGN;
    strcpy(intermediate_code[ic_count].operand1, intermediate_code[ic_count - 1].result); // Result of the expression
    strcpy(intermediate_code[ic_count].operand2, var_name);
    ic_count++;
}

// Handles simple expressions with '+' and '-'
void parse_expression()
{
    char temp_var[256];
    sprintf(temp_var, "T%d", ic_count); // Use a temporary variable name

    parse_term();
    strcpy(intermediate_code[ic_count - 1].result, temp_var);

    while (current_token.type == TOKEN_PLUS || current_token.type == TOKEN_MINUS)
    {
        TokenType op_type = current_token.type;
        match(op_type);

        char op1[256];
        strcpy(op1, temp_var);

        parse_term();

        // Generate an instruction for the operation
        if (op_type == TOKEN_PLUS)
        {
            intermediate_code[ic_count].type = INSTR_ADD;
        }
        else
        {
            intermediate_code[ic_count].type = INSTR_SUB;
        }

        strcpy(intermediate_code[ic_count].operand1, op1);
        strcpy(intermediate_code[ic_count].operand2, intermediate_code[ic_count - 1].result);
        sprintf(temp_var, "T%d", ic_count);
        strcpy(intermediate_code[ic_count].result, temp_var);
        ic_count++;
    }
}

// Handles numbers and identifiers within expressions
void parse_term()
{
    if (current_token.type == TOKEN_NUMBER)
    {
        intermediate_code[ic_count].type = INSTR_DECLARE;
        strcpy(intermediate_code[ic_count].operand1, "LITERAL");
        strcpy(intermediate_code[ic_count].operand2, current_token.value);
        sprintf(intermediate_code[ic_count].result, "L%d", ic_count);
        ic_count++;
        match(TOKEN_NUMBER);
    }
    else if (current_token.type == TOKEN_IDENTIFIER)
    {
        // Ensure the variable exists
        get_symbol_index(current_token.value);

        intermediate_code[ic_count].type = INSTR_DECLARE;
        strcpy(intermediate_code[ic_count].operand1, "LITERAL");
        strcpy(intermediate_code[ic_count].operand2, current_token.value);
        sprintf(intermediate_code[ic_count].result, "L%d", ic_count);
        ic_count++;
        match(TOKEN_IDENTIFIER);
    }
    else
    {
        fprintf(stderr, "Syntax Error on line %d: Expected number or identifier in expression.\n", line_number);
        exit(1);
    }
}

// Parser function for a WRITE statement (e.g., WRITE (6,*) 12345)
void parse_write_statement()
{
    match(TOKEN_WRITE);
    match(TOKEN_LPAREN);
    match(TOKEN_NUMBER); // Channel
    match(TOKEN_COMMA);
    match(TOKEN_UNKNOWN); // Format, for simplicity we accept '*'
    match(TOKEN_RPAREN);

    if (current_token.type == TOKEN_IDENTIFIER)
    {
        get_symbol_index(current_token.value); // Check if declared
        intermediate_code[ic_count].type = INSTR_WRITE_VAR;
        strcpy(intermediate_code[ic_count].operand1, current_token.value);
        match(TOKEN_IDENTIFIER);
    }
    else if (current_token.type == TOKEN_NUMBER)
    {
        intermediate_code[ic_count].type = INSTR_WRITE_VAL;
        strcpy(intermediate_code[ic_count].operand1, current_token.value);
        match(TOKEN_NUMBER);
    }
    else
    {
        fprintf(stderr, "Syntax Error on line %d: Expected identifier or number after WRITE\n", line_number);
        exit(1);
    }
    ic_count++;
}

// Parser for IF statements
void parse_if_statement()
{
    match(TOKEN_IF);

    // Parse the condition
    parse_expression();
    char condition_result_var[256];
    strcpy(condition_result_var, intermediate_code[ic_count - 1].result);

    match(TOKEN_LESS_THAN); // Simplified: only support `<` for now
    parse_expression();
    char comparison_var[256];
    strcpy(comparison_var, intermediate_code[ic_count - 1].result);

    match(TOKEN_THEN);

    // Placeholder for the JUMP_IF_FALSE instruction
    int jump_instr_index = ic_count;
    intermediate_code[ic_count].type = INSTR_JUMP_IF_FALSE;
    strcpy(intermediate_code[ic_count].operand1, condition_result_var);
    // The jump target will be filled in later
    ic_count++;

    // Parse the statements inside the IF block
    while (current_token.type != TOKEN_ENDIF)
    {
        parse_statement();
    }

    match(TOKEN_ENDIF);

    // Now, go back and fill in the jump target
    sprintf(intermediate_code[jump_instr_index].result, "%d", ic_count);
}

// Main parser entry point
void parse_program()
{
    // Start with the first token
    consume();

    // Process statements until we hit the end of the file
    while (current_token.type != TOKEN_END_FILE)
    {
        parse_statement();
    }

    // Add the final STOP instruction
    intermediate_code[ic_count].type = INSTR_STOP;
    ic_count++;
}

// Function to determine what kind of statement we have
void parse_statement()
{
    if (current_token.type == TOKEN_INTEGER || current_token.type == TOKEN_REAL)
    {
        parse_declaration();
    }
    else if (current_token.type == TOKEN_WRITE)
    {
        parse_write_statement();
    }
    else if (current_token.type == TOKEN_IF)
    {
        parse_if_statement();
    }
    else if (current_token.type == TOKEN_IDENTIFIER)
    {
        parse_assignment();
    }
    else if (current_token.type == TOKEN_STOP)
    {
        intermediate_code[ic_count].type = INSTR_STOP;
        ic_count++;
        match(TOKEN_STOP);
    }
    else
    {
        fprintf(stderr, "Syntax Error on line %d: Unknown statement starting with '%s'\n", line_number, current_token.value);
        exit(1);
    }
}

// --- Interpreter (Code Generation and Execution) ---
// This acts as our "machine" that runs the intermediate code.

int variable_values[100] = {0}; // Simple store for integer values
int stack[100] = {0};
int sp = -1;

void execute_intermediate_code()
{
    int pc = 0; // Program Counter
    printf("\n--- Executing Intermediate Code ---\n");
    while (pc < ic_count)
    {
        IntermediateCode *instr = &intermediate_code[pc];

        switch (instr->type)
        {
        case INSTR_DECLARE:
            // Declaration is handled during parsing, no-op for execution
            break;
        case INSTR_ASSIGN:
        {
            int var_index = get_symbol_index(instr->operand2);
            int result_index = get_symbol_index(instr->operand1);
            variable_values[var_index] = variable_values[result_index];
            break;
        }
        case INSTR_ADD:
        {
            int op1_index = get_symbol_index(instr->operand1);
            int op2_index = get_symbol_index(instr->operand2);
            int result_index = get_symbol_index(instr->result);
            variable_values[result_index] = variable_values[op1_index] + variable_values[op2_index];
            break;
        }
        case INSTR_SUB:
        {
            int op1_index = get_symbol_index(instr->operand1);
            int op2_index = get_symbol_index(instr->operand2);
            int result_index = get_symbol_index(instr->result);
            variable_values[result_index] = variable_values[op1_index] - variable_values[op2_index];
            break;
        }
        case INSTR_JUMP_IF_FALSE:
        {
            int op1_index = get_symbol_index(instr->operand1);
            if (variable_values[op1_index] == 0)
            {
                pc = atoi(instr->result) - 1; // Subtract 1 because pc is incremented below
            }
            break;
        }
        case INSTR_JUMP:
            pc = atoi(instr->result) - 1;
            break;
        case INSTR_WRITE_VAL:
            printf("Output: %s\n", instr->operand1);
            break;
        case INSTR_WRITE_VAR:
        {
            int var_index = get_symbol_index(instr->operand1);
            printf("Output: %d\n", variable_values[var_index]);
            break;
        }
        case INSTR_STOP:
            printf("\nExecution Finished.\n");
            return;
        }
        pc++;
    }
}

// --- Main function to run the compiler stages ---
int main()
{
    // Example Fortran-like code with new features
    const char *test_code =
        "INTEGER x, y\n"
        "x = 10 + 5\n"
        "y = 20\n"
        "WRITE (6,*) x\n"
        "IF x < y THEN\n"
        "  x = y - 5\n"
        "ENDIF\n"
        "WRITE (6,*) x\n"
        "STOP";

    // Allocate and copy the source code to our buffer
    source_code = (char *)malloc(strlen(test_code) + 1);
    if (source_code == NULL)
    {
        fprintf(stderr, "Memory allocation failed\n");
        return 1;
    }
    strcpy(source_code, test_code);

    printf("--- Lexical Analysis and Parsing ---\n\n");
    parse_program();

    printf("\nParsing complete. Symbol Table:\n");
    for (int i = 0; i < st_count; i++)
    {
        printf("Name: %s, Type: %s\n", symbol_table[i].name,
               (symbol_table[i].type == TOKEN_INTEGER) ? "INTEGER" : "REAL");
    }

    printf("\nGenerated Intermediate Code:\n");
    for (int i = 0; i < ic_count; i++)
    {
        printf("%d: Type: %d, Op1: %s, Op2: %s, Result: %s\n",
               i,
               intermediate_code[i].type,
               intermediate_code[i].operand1,
               intermediate_code[i].operand2,
               intermediate_code[i].result);
    }

    execute_intermediate_code();

    // Clean up memory
    free(source_code);
    source_code = NULL;

    return 0;
}
