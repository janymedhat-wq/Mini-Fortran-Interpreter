# Fortra — A Mini Fortran-Like Compiler & Interpreter

**Fortra** is a toy compiler/interpreter written in C that mimics a subset of classic Fortran.  
It walks through the core stages of compilation: lexical analysis, parsing, intermediate code generation, and execution.  

---

## ✨ Features

- **Lexer**  
  Breaks the input source code into tokens (identifiers, keywords, operators, etc.).

- **Parser**  
  Supports:
  - Variable declarations (`INTEGER`, `REAL`)
  - Assignments (`x = 10 + y`)
  - Arithmetic expressions (`+`, `-`)
  - Conditional execution with `IF ... THEN ... ENDIF`
  - Output with `WRITE`
  - Program termination with `STOP`

- **Intermediate Code Generator**  
  Produces a simple three-address code–style representation with instructions such as:
  - `INSTR_ASSIGN`
  - `INSTR_ADD`
  - `INSTR_SUB`
  - `INSTR_WRITE_VAL`
  - `INSTR_WRITE_VAR`
  - `INSTR_STOP`

- **Symbol Table**  
  - Stores variable names, types, and values.  
  - Prevents redeclarations.  
  - Reports use of undeclared variables with helpful error messages.

- **Interpreter**  
  Executes the generated intermediate code using a simple virtual machine model.

---

## 📝 Example Program

Here’s a sample Fortran-like program that Fortra can parse and run:

```fortran
INTEGER x, y
x = 10 + 5
y = 20
WRITE (6,*) x
IF x < y THEN
  x = y - 5
ENDIF
WRITE (6,*) x
STOP```
