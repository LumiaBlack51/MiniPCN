# MiniPCN CFG

每次实现一个区域时，先为该区域的代表性规则推导 FIRST、FOLLOW 和 LL(1) 表，再写对应的 Parser 代码并用例子验证。推导 FOLLOW 时也要看其他区域如何引用这条规则。例如 `Expression` 后面的 `]` 来自下标规则，`;` 来自语句规则。

文法和 FIRST 集用 `ε` 表示空串，`∅` 表示空集合。

## 1. 程序入口和变量声明

对应 `parse_program` 和 `parse_declaration`。可以先推导 `Dimension`。看到 `[` 时继续读数组维度，看到 `;` 时结束。顶层的声明和函数定义共用「类型和名字」前缀，读完这两项后看 `(`、`[` 或 `;` 决定分支。

```text
Program -> TopLevel MoreTopLevels EOF
MoreTopLevels -> TopLevel MoreTopLevels | ε
TopLevel -> AllType ID DeclarationTail
DeclarationTail -> Dimension ; | ( ParaList ) Block
AllType -> num | char | string | void
Dimension -> [ TOK_INTEGER ] Dimension | ε
```

```
FIRST(Program) = num | char | string | void
FIRST(MoreTopLevels) = num | char | string | void | ε
FIRST(TopLevel) = num | char | string | void
FIRST(DeclarationTail) = [ | ; | (
FIRST(AllType) = num | char | string | void
FIRST(Dimension) = [ | ε

FOLLOW(Program) = $
FOLLOW(MoreTopLevels) = EOF
FOLLOW(TopLevel) = EOF | num | char | string | void
FOLLOW(DeclarationTail) = EOF | num | char | string | void
FOLLOW(AllType) = ID
FOLLOW(Dimension) = ;
```

## 2. 函数定义和形参

可以先推导 `ParaList` 和 `RestParaList`，覆盖 `()`、`(void)` 和逗号分隔的形参。实现时可先接上第 5 区的空 `Block`，跑通 `void main() {}`。

```text
ParaList -> BaseType ID RestParaList | void | ε
RestParaList -> , BaseType ID RestParaList | ε
Declaration -> BaseType ID Dimension ;
BaseType -> num | char | string
```

```
FIRST(ParaList) = num | char | string | void | ε
FIRST(RestParaList) = , | ε
FIRST(Declaration) = num | char | string
FIRST(BaseType) = num | char | string

FOLLOW(ParaList) = )
FOLLOW(RestParaList) = )
FOLLOW(Declaration) = num | char | string | ID | ; | ( | TOK_INTEGER | TOK_RATIONAL | TOK_STRING_LITERAL | TOK_CHARACTER | - | { | } | TOK_IF | TOK_WHILE | TOK_DO | TOK_FOR | TOK_BREAK | TOK_RETURN
FOLLOW(BaseType) = ID
```

## 3. 基本表达式、函数调用和下标

可以先推导 `CALLINDEX` 和 `ArgList`，用 `a`、`f()`、`f(a, b)` 和 `a[i][j]` 检查各分支。读完 `ID` 后，看 `(`、`[` 或合法的后续 token 决定如何继续。

```text
Primary -> ID CALLINDEX | ( Expression ) | TOK_INTEGER | TOK_RATIONAL | TOK_STRING_LITERAL | TOK_CHARACTER
CALLINDEX -> ( ArgList ) | Index
Call -> ID ( ArgList )
ArgList -> Expression RestArguments | ε
RestArguments -> , Expression RestArguments | ε
Index -> [ Expression ] RestIndex | ε
RestIndex -> [ Expression ] RestIndex | ε
```

当前文法用 `ID CALLINDEX` 解析调用，独立规则 `Call` 没有被其他规则引用，所以它的 FOLLOW 为空集合。

```
FIRST(Primary) = ID | ( | TOK_INTEGER | TOK_RATIONAL | TOK_STRING_LITERAL | TOK_CHARACTER
FIRST(CALLINDEX) = ( | [ | ε
FIRST(Call) = ID
FIRST(ArgList) = ID | ( | TOK_INTEGER | TOK_RATIONAL | TOK_STRING_LITERAL | TOK_CHARACTER | - | ε
FIRST(RestArguments) = , | ε
FIRST(Index) = [ | ε
FIRST(RestIndex) = [ | ε

FOLLOW(Primary) = ; | ) | , | ] | - | + | * | / | // | < | <= | > | >= | == | != | =
FOLLOW(CALLINDEX) = ; | ) | , | ] | - | + | * | / | // | < | <= | > | >= | == | != | =
FOLLOW(Call) = ∅
FOLLOW(ArgList) = )
FOLLOW(RestArguments) = )
FOLLOW(Index) = ; | ) | , | ] | - | + | * | / | // | < | <= | > | >= | == | != | =
FOLLOW(RestIndex) = ; | ) | , | ] | - | + | * | / | // | < | <= | > | >= | == | != | =
```

## 4. 运算符优先级和赋值

对应 `parse_expression` 的各个优先级层。可以选 `AssignTail` 和 `RestTerm` 来推导，用 `a = b = c` 和 `a - b - c` 检查生成的树分别向右和向左结合。

```text
Expression -> Equality AssignTail
AssignTail -> = Expression | ε
Equality -> Logic RestLogic
RestLogic -> == Logic RestLogic | != Logic RestLogic | ε
Logic -> Relation RestRelation
RestRelation -> > Relation RestRelation | >= Relation RestRelation | < Relation RestRelation | <= Relation RestRelation | ε
Relation -> Term RestTerm
RestTerm -> + Term RestTerm | - Term RestTerm | ε
Term -> Factor RestFactor
RestFactor -> * Factor RestFactor | / Factor RestFactor | // Factor RestFactor | ε
Factor -> - Factor | Primary
```

```
FIRST(Expression) = ID | ( | TOK_INTEGER | TOK_RATIONAL | TOK_STRING_LITERAL | TOK_CHARACTER | -
FIRST(AssignTail) = = | ε
FIRST(Equality) = ID | ( | TOK_INTEGER | TOK_RATIONAL | TOK_STRING_LITERAL | TOK_CHARACTER | -
FIRST(RestLogic) = == | != | ε
FIRST(Logic) = ID | ( | TOK_INTEGER | TOK_RATIONAL | TOK_STRING_LITERAL | TOK_CHARACTER | -
FIRST(RestRelation) = < | <= | > | >= | ε
FIRST(Relation) = ID | ( | TOK_INTEGER | TOK_RATIONAL | TOK_STRING_LITERAL | TOK_CHARACTER | -
FIRST(Term) = ID | ( | TOK_INTEGER | TOK_RATIONAL | TOK_STRING_LITERAL | TOK_CHARACTER | -
FIRST(RestTerm) = + | - | ε
FIRST(RestFactor) = * | / | // | ε
FIRST(Factor) = ID | ( | TOK_INTEGER | TOK_RATIONAL | TOK_STRING_LITERAL | TOK_CHARACTER | -

FOLLOW(Expression) = ; | ) | , | ]
FOLLOW(AssignTail) = ; | ) | , | ]
FOLLOW(Equality) = ; | ) | , | ] | =
FOLLOW(RestLogic) = ; | ) | , | ] | =
FOLLOW(Logic) = ; | ) | , | ] | == | != | =
FOLLOW(RestRelation) = ; | ) | , | ] | == | != | =
FOLLOW(Relation) = ; | ) | , | ] | < | <= | > | >= | == | != | =
FOLLOW(Term) = ; | ) | , | ] | - | + | < | <= | > | >= | == | != | =
FOLLOW(RestTerm) = ; | ) | , | ] | < | <= | > | >= | == | != | =
FOLLOW(RestFactor) = ; | ) | , | ] | - | + | < | <= | > | >= | == | != | =
FOLLOW(Factor) = ; | ) | , | ] | - | + | * | / | // | < | <= | > | >= | == | != | =
```

## 5. 块和语句

对应 `parse_statement` 和块解析。可以先推导 `BlockBody`、`IfTail` 或 `ReturnValue`，从空块和表达式语句开始，再接上分支、循环、`break` 和 `return`。

```text
Block -> { BlockBody }
BlockBody -> Declaration BlockBody | Statement BlockBody | ε
Statement -> ExpressionStatement | Ifstatement | WhileStatement | ForStatement | DoWhileStatement | Block | BreakStatement | ReturnStatement | ;
ExpressionStatement -> Expression ;
Ifstatement -> TOK_IF ( Expression ) Block IfTail
IfTail -> ε | elif ( Expression ) Block IfTail | else Block
WhileStatement -> TOK_WHILE ( Expression ) Block
ForStatement -> TOK_FOR ( Expression ; Expression ; Expression ) Block
DoWhileStatement -> TOK_DO Block TOK_WHILE ( Expression ) ;
BreakStatement -> TOK_BREAK ;
ReturnStatement -> TOK_RETURN ReturnValue ;
ReturnValue -> Expression | ε
```

```
FIRST(Block) = {
FIRST(BlockBody) = num | char | string | ID | ; | ( | TOK_INTEGER | TOK_RATIONAL | TOK_STRING_LITERAL | TOK_CHARACTER | - | { | TOK_IF | TOK_WHILE | TOK_DO | TOK_FOR | TOK_BREAK | TOK_RETURN | ε
FIRST(Statement) = ID | ; | ( | TOK_INTEGER | TOK_RATIONAL | TOK_STRING_LITERAL | TOK_CHARACTER | - | { | TOK_IF | TOK_WHILE | TOK_DO | TOK_FOR | TOK_BREAK | TOK_RETURN
FIRST(ExpressionStatement) = ID | ( | TOK_INTEGER | TOK_RATIONAL | TOK_STRING_LITERAL | TOK_CHARACTER | -
FIRST(Ifstatement) = TOK_IF
FIRST(IfTail) = elif | else | ε
FIRST(WhileStatement) = TOK_WHILE
FIRST(ForStatement) = TOK_FOR
FIRST(DoWhileStatement) = TOK_DO
FIRST(BreakStatement) = TOK_BREAK
FIRST(ReturnStatement) = TOK_RETURN
FIRST(ReturnValue) = ID | ( | TOK_INTEGER | TOK_RATIONAL | TOK_STRING_LITERAL | TOK_CHARACTER | - | ε

FOLLOW(Block) = num | char | string | void | EOF | ID | ; | ( | TOK_INTEGER | TOK_RATIONAL | TOK_STRING_LITERAL | TOK_CHARACTER | - | { | } | TOK_IF | elif | else | TOK_WHILE | TOK_DO | TOK_FOR | TOK_BREAK | TOK_RETURN
FOLLOW(BlockBody) = }
FOLLOW(Statement) = num | char | string | ID | ; | ( | TOK_INTEGER | TOK_RATIONAL | TOK_STRING_LITERAL | TOK_CHARACTER | - | { | } | TOK_IF | TOK_WHILE | TOK_DO | TOK_FOR | TOK_BREAK | TOK_RETURN
FOLLOW(ExpressionStatement) = num | char | string | ID | ; | ( | TOK_INTEGER | TOK_RATIONAL | TOK_STRING_LITERAL | TOK_CHARACTER | - | { | } | TOK_IF | TOK_WHILE | TOK_DO | TOK_FOR | TOK_BREAK | TOK_RETURN
FOLLOW(Ifstatement) = num | char | string | ID | ; | ( | TOK_INTEGER | TOK_RATIONAL | TOK_STRING_LITERAL | TOK_CHARACTER | - | { | } | TOK_IF | TOK_WHILE | TOK_DO | TOK_FOR | TOK_BREAK | TOK_RETURN
FOLLOW(IfTail) = num | char | string | ID | ; | ( | TOK_INTEGER | TOK_RATIONAL | TOK_STRING_LITERAL | TOK_CHARACTER | - | { | } | TOK_IF | TOK_WHILE | TOK_DO | TOK_FOR | TOK_BREAK | TOK_RETURN
FOLLOW(WhileStatement) = num | char | string | ID | ; | ( | TOK_INTEGER | TOK_RATIONAL | TOK_STRING_LITERAL | TOK_CHARACTER | - | { | } | TOK_IF | TOK_WHILE | TOK_DO | TOK_FOR | TOK_BREAK | TOK_RETURN
FOLLOW(ForStatement) = num | char | string | ID | ; | ( | TOK_INTEGER | TOK_RATIONAL | TOK_STRING_LITERAL | TOK_CHARACTER | - | { | } | TOK_IF | TOK_WHILE | TOK_DO | TOK_FOR | TOK_BREAK | TOK_RETURN
FOLLOW(DoWhileStatement) = num | char | string | ID | ; | ( | TOK_INTEGER | TOK_RATIONAL | TOK_STRING_LITERAL | TOK_CHARACTER | - | { | } | TOK_IF | TOK_WHILE | TOK_DO | TOK_FOR | TOK_BREAK | TOK_RETURN
FOLLOW(BreakStatement) = num | char | string | ID | ; | ( | TOK_INTEGER | TOK_RATIONAL | TOK_STRING_LITERAL | TOK_CHARACTER | - | { | } | TOK_IF | TOK_WHILE | TOK_DO | TOK_FOR | TOK_BREAK | TOK_RETURN
FOLLOW(ReturnStatement) = num | char | string | ID | ; | ( | TOK_INTEGER | TOK_RATIONAL | TOK_STRING_LITERAL | TOK_CHARACTER | - | { | } | TOK_IF | TOK_WHILE | TOK_DO | TOK_FOR | TOK_BREAK | TOK_RETURN
FOLLOW(ReturnValue) = ;
```
