# MiniPCN — Language Specification

Version 1.0 · Compiler Construction Exam Practice

This is a deliberately reduced, C-style teaching language inspired by PCN. It defines what programs mean, not how a compiler must implement them. The exercise is to design a scanner, a recursive-descent parser, and a semantic analyzer in C. Code generation and execution are out of scope.

The specification intentionally does not provide regular expressions, finite automata, a context-free grammar, FIRST/FOLLOW sets, parsing routines, or semantic-analysis algorithms. The student must derive those independently.

## 1. Source text and lexical elements

Source text is ASCII. It is case-sensitive. Spaces, tabs and line endings separate tokens but are otherwise insignificant. Both LF and CRLF are accepted. A line comment begins with `#` outside a character or string literal and continues to the end of the line or file. Comments and whitespace do not produce tokens. The scanner must produce an explicit end-of-file token.

Every token records its kind, original lexeme, source file name (or source identifier), and starting line and column (both one-based). EOF is located at the end of the input. A lexical error is reported rather than silently discarding the invalid input.

### 1.1 Identifiers and reserved words

An identifier begins with an ASCII letter or underscore. The remaining characters, if any, are ASCII letters, digits or underscores. An identifier cannot be a reserved word. Reserved words are matched as whole identifiers, not as prefixes (for example, `whileCount` is an identifier).

Reserved words:

| Group | Words |
| --- | --- |
| Types | `num`, `char`, `string`, `void` |
| Selection | `if`, `elif`, `else` |
| Iteration | `while`, `do`, `for` |
| Control | `break`, `return` |

### 1.2 Literals

- An integer literal consists of one or more decimal digits. Leading zeros are accepted and still denote decimal notation.
- A rational literal consists of two nonempty sequences of decimal digits separated by a single vertical bar, with no intervening whitespace (e.g., `49|75`). A zero denominator is lexically well-formed but is a semantic error. The sign is never part of a numeric literal: `-3|4` is a unary operator followed by a rational literal.
- A character literal is enclosed in single quotes and represents exactly one ASCII character or one supported escape. Empty or multi-character character literals are invalid.
- A string literal is enclosed in double quotes and represents zero or more ASCII characters or supported escapes. The empty string is valid.
- The supported escapes in both character and string literals are `\n`, `\r`, `\t`, `\0`, `\\`, `\'`, and `\"`. Raw line breaks within literals and unknown escapes are invalid. An unescaped matching quote terminates the literal; a matching quote within its content must be escaped. Backslash begins an escape.
- A digit-starting literal immediately followed by a letter or underscore, without a delimiter, is invalid (e.g., `12abc`). A vertical bar is not a standalone operator; `3|` and `3||4` are invalid. Floating-point notation, hexadecimal literals, and scientific notation are unsupported.

The scanner retains the raw lexeme. Decoding values, numeric overflow handling beyond what the test inputs require, and exact rational arithmetic are not required for this exercise.

### 1.3 Operators and separators

| Category | Accepted lexemes |
| --- | --- |
| Arithmetic | `+`, `-`, `*`, `/`, `//` |
| Relational | `<`, `<=`, `>`, `>=` |
| Equality | `==`, `!=` |
| Assignment | `=` |
| Delimiters | `(`, `)`, `[`, `]`, `{`, `}`, `;`, `,` |

When multiple operators share a prefix, the scanner must consume the longest valid operator. In this language `//` is integer division, not a comment. A standalone `!` is invalid. Other operators, including logical, bitwise, increment and decrement operators, are not supported.

## 2. Program organization

A program is a nonempty sequence of global variable declarations and function definitions. Statements outside functions are invalid. There must be exactly one global function named `main`, with return type `void` and no parameters. The main function is not required to appear last.

Use C-style braces and semicolons; indentation is not syntactically significant. The course's full PCN colon/indentation conventions are not used here.

### 2.1 Types and variable declarations

The scalar types are:

| Type | Meaning |
| --- | --- |
| `num` | A number, including integers and rational numbers |
| `char` | A single ASCII character |
| `string` | A string value |
| `void` | No value; valid only as a function return type or the special empty parameter marker |

A declaration has a type, one identifier, and a terminating semicolon. Initializers, comma-separated declarations, and declarations inside expressions are not supported. Global and local variables may have scalar types or array types. A variable of type `void` is invalid.

Examples:

```c
num count;
char letter;
string message;
num values[5];
char grid[3][4];
```

An array has one or more dimensions, written after its name. Each dimension is a positive integer literal. Dimension expressions and zero-sized arrays are not allowed. Any non-void scalar type may be an array element type. The number of dimensions and each declared size are part of its type information.

Array indexing does not change the declared array. Each index selects one dimension; a multidimensional array element is selected by successive bracketed indices. Each index is an expression, not necessarily a literal.

### 2.2 Functions

A function definition has a return type, a name, a parenthesized parameter list, and a braced body.

A parameter is a non-void scalar type and an identifier. Multiple parameters are separated by commas. An empty parameter list can be written as `()` or `(void)`. Array parameters, default arguments, overloading, variadic functions, function prototypes and nested function definitions are not supported.

Examples:

```c
num add(num x, num y)
{
    return x + y;
}

void main()
{
    num x;
    x = add(2, 3);
}
```

A function can call a previously declared function, including itself. Calls to functions defined later are invalid. All arguments are passed by value. A function call may have zero or more comma-separated expression arguments.

## 3. Expressions

Expressions may include literals, identifiers, parenthesized expressions, array indexing, named function calls, unary negation, binary arithmetic, relational comparisons, equality comparisons and assignment. A call must target a function name, and an indexed object must ultimately be an array name. Arbitrary callable values and indexing a function result are not supported.

### 3.1 Precedence and associativity

The following table states the required behavior, from highest precedence to lowest. The student must independently express these constraints in a context-free grammar and recursive-descent parser.

| Precedence | Operators or constructs | Associativity |
| --- | --- | --- |
| Highest | Primary expressions, parentheses, function calls, array indexing | Successive array indices bind from left to right |
| | Unary negation: `-` | Right |
| | Multiplication, division, integer division: `*`, `/`, `//` | Left |
| | Addition and subtraction: `+`, `-` | Left |
| | Relational: `<`, `<=`, `>`, `>=` | Left |
| | Equality: `==`, `!=` | Left |
| Lowest | Assignment: `=` | Right |

Parentheses override the normal precedence. Repeated binary relational and equality operators are syntactically allowed and associate to the left; type checking still applies to the resulting operations.

Assignment is an expression and yields the assigned value. Its left operand must be an assignable scalar location (a scalar variable or a fully indexed array element). Other left operands are rejected no later than semantic analysis. Parentheses around an otherwise assignable location do not change its assignability.

## 4. Statements and blocks

A block is enclosed in braces. It may contain zero or more variable declarations and statements, in any order. Declarations are visible only after their declaration point. Functions cannot be defined in blocks.

An expression followed by a semicolon is an expression statement. A semicolon alone is an empty statement. A block may also appear as a standalone statement.

All selection and iteration bodies must be braced blocks. Parentheses around conditions are mandatory. There is no trailing semicolon after an if or while block or a for block. The do-while statement has one mandatory trailing semicolon.

### 4.1 Selection

An if statement consists of an initial condition and block. It may be followed by zero or more elif clauses and then at most one else clause. Each elif has its own condition and block; else has no condition. An elif or else cannot stand alone.

```c
if (x < 0)
{
    x = 0;
}
elif (x == 0)
{
    x = 1;
}
else
{
    x = x + 1;
}
```

### 4.2 Iteration

A while statement tests its condition before the body. A do-while statement executes the body before testing the condition.

A for statement contains exactly three expressions (initialization, condition and update), separated by two semicolons, followed by a braced block. Empty clauses and declarations in a for header are intentionally not supported. The condition is tested before each iteration, and the update follows the body.

```c
while (i < 5)
{
    i = i + 1;
}

do
{
    i = i - 1;
}
while (i > 0);

for (i = 0; i < 5; i = i + 1)
{
    values[i] = i * 2;
}
```

### 4.3 Break and return

A break statement is `break;`. It exits the nearest enclosing loop. It must be inside a while, do-while or for body, possibly inside nested if statements or standalone blocks.

A return statement is either `return;` or `return expression;`. Every return is associated with the surrounding function. A void function can return without a value; a non-void function must supply a value whenever it uses a return statement. Complete all-path return analysis is not required.

## 5. Static semantics

The analyzer checks the meaning of a syntactically valid program. It produces hierarchical symbol tables, resolved identifier references, expression type annotations, and semantic diagnostics.

### 5.1 Names, scopes and symbol information

- There is one global scope for global variables and functions.
- Every function has its own scope, whose parent is the global scope. Its parameters and declarations in the outermost body share this scope.
- Each other block (including each if/elif/else branch and loop body) creates a separate nested scope. A for header creates no additional scope.
- Names are visible only after their declaration. A function name is visible within its own body. A declaration in an inner scope may shadow a name from an outer scope, but redeclaring a name in the same scope is an error. Functions and variables share one name namespace; a local variable that shadows a function makes that name non-callable in its scope.
- A reference must resolve to the nearest visible matching declaration. A reference before a later local declaration may resolve to an already-visible outer declaration.
- Each symbol records at least its name, kind (variable, array, parameter or function), type, declaration location, owning scope and reference locations. Functions also record their parameter types in order. Array type information includes dimensions and sizes.
- The required data structure is a hierarchical collection of hash-based symbol tables with collision handling. The exercise must support insertion, scoped lookup and reference recording. For collision tests, the table capacity may be configurable.

### 5.2 Type rules

There are no implicit conversions between `num`, `char`, and `string`. A character literal has type char; a string literal has type string; both integer and rational literals have type num. Void is not a scalar value.

| Construct | Required operands | Result or requirement |
| --- | --- | --- |
| Unary negation | num | num |
| Arithmetic | two num values | num |
| Relational operators | two num values | num (0 or 1) |
| Equality operators | two scalar values of the same non-void type | num (0 or 1) |
| Assignment | assignable scalar left side and same scalar type on the right | left side's type |
| Array indexing | array and num index | type with one fewer dimension, or scalar element type |
| Function call | matching argument count, order and scalar types | declared return type |
| Conditions | num | zero is false; nonzero is true |
| Return with value | same scalar type as non-void function return type | valid return |
| Return without value | void function | valid return |

String concatenation and string indexing are not supported; an array of strings can be indexed to obtain a string value. Arrays cannot be assigned, compared or passed to scalar parameters. Partially indexed arrays can be used only as the operand of a further index, not as scalar values.

A num index must be integer-valued when executed, but the analyzer need only check its static type, not evaluate values or prove bounds. Similarly, integer division's value-level rules, arithmetic overflow and general division-by-zero detection are not required. A lexically well-formed rational literal with a zero denominator is an explicit semantic error.

A void function call may be used as an expression statement but not as a value in assignments, arguments, operators, conditions or return expressions. An expression statement may discard a non-void scalar result. A bare array or function name is not a valid scalar expression statement.

### 5.3 Required error classes

The compiler must distinguish lexical, syntactic and semantic errors. Exact message wording is not graded; diagnostics should identify the source location and the error category. Stop after the first lexical or syntactic error; recovery is optional. An analyzer may stop on its first semantic error or collect several.

Semantic errors include undeclared names, references before declaration (when no outer declaration is visible), duplicate declarations, using void as a variable type, invalid array sizes or indexing, calling a non-function, wrong argument count or type, invalid operands or assignments, invalid conditions or returns, break outside a loop, a zero rational denominator, and missing or invalid main. Do not require code generation, definite-assignment analysis, control-flow graphs, all-path return checking, or runtime memory checks.

## 6. Selected complete example

```c
num matrix[2][3];

num sum(num row, num n)
{
    num i;
    num result;
    result = 0;

    for (i = 0; i < n; i = i + 1)
    {
        result = result + matrix[row][i];
    }

    return result;
}

void main()
{
    num total;
    char tag;
    string label;

    matrix[0][0] = -3|4;
    matrix[0][1] = 2;
    tag = 'A';
    label = "row #0";

    total = sum(0, 2);

    if (total < 0)
    {
        num total;
        total = 0;
    }
    elif (total == 0)
    {
        label = "zero";
    }
    else
    {
        label = "positive";
    }

    do
    {
        total = total - 1;
        if (total < 0)
        {
            break;
        }
    }
    while (total > 0);

    return;
}
```

## 7. Exercise outputs and deliverables

The student should produce the following, independently of the scaffold:

1. Regular expressions and finite-automaton diagrams (DFA/NFA as appropriate) for identifiers, numeric literals, character literals, string literals, and operator recognition. Include accepting states and relevant invalid transitions; test boundary cases.
2. A complete CFG for MiniPCN, plus suitable transformations for recursive-descent parsing. Derive FIRST/FOLLOW sets and an LL(1) table for representative subgrammars; document any lookahead or left factoring needed for the full language instead of assuming it is LL(1).
3. A scanner that consumes source text and returns a token list, recording locations.
4. A recursive-descent parser that consumes the token list and returns a tree (an AST-style parse tree with expression structure, declarations, statements, and ordered children). Explain cursor preconditions and postconditions.
5. An analyzer that constructs scoped hash symbol tables, records declarations and references, and annotates the tree through type checking. The course expects a pre-order-oriented symbol-building traversal and a post-order-oriented type-checking traversal; the student decides the concrete algorithm, including scope entry/exit and visibility timing.
6. Tests for valid and invalid inputs at each stage. Test both independent stage inputs and the integrated pipeline. No interpreter or code generator is required.

Reference scope: the course Final Review (Fall 2026), Oct 14 and Oct 21 class logs, and the PCN language release inform the coverage. This MiniPCN specification is an independent practice design, not the original PCN assignment or an official exam specification.
