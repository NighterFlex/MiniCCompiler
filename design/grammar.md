# MiniC grammar and predictive parsing

The parser checks the token stream and builds a tree. Type checking and declaration lookup follow in semantic analysis.

## Before transforming the grammar

An expression rule such as `E -> E + E | E * E | E ^ E | INTEGER` is ambiguous. For `2 + 3 * 4`, it can group either the addition or the multiplication first. It is also left-recursive. A recursive-descent function following `E -> E + E` would call itself before reading a token.

The transformed grammar gives operators separate levels. From tightest to loosest, the levels are parentheses and values, powers, unary signs, multiplication and division, addition and subtraction, and comparison. For example, `-2^2` groups as `-(2^2)`, and `2^3^2` groups as `2^(3^2)`. A comparison can have one comparison operator at that level.

Replacing `Sum -> Sum + Product | Sum - Product | Product` with `Sum -> Product SumTail` removes left recursion. The parser stores the sum as an ordered list of products and operators. When generating code, read that list from left to right, so `9 - 3 - 2` groups as `(9 - 3) - 2`. The same rule applies to multiplication and division.

The two original if rules share a prefix: `if ( Expr ) Block` and `if ( Expr ) Block else Block`. Left factoring moves the choice into `ElseOpt` after reading the shared prefix. Braces are required for `if`, `else`, and `while` bodies. In nested conditionals, the braces show which `if` can own the `else`.

## Predictive grammar

`EPS` means that a production can match nothing. `EOF` is emitted by the scanner. `$` marks the end of the parsing input after that token.

```text
Program -> Statements EOF
Statements -> Statement Statements | EPS
Statement -> Type IDENTIFIER Init ; | IDENTIFIER = Expr ; | if ( Expr ) Block ElseOpt | while ( Expr ) Block | print ( PrintArg ) ;
Type -> int | float
Init -> = Expr | EPS
Block -> { Statements }
ElseOpt -> else Block | EPS
PrintArg -> STRING | Expr
Expr -> Sum CompareTail
CompareTail -> RelOp Sum | EPS
RelOp -> == | != | < | <= | > | >=
Sum -> Product SumTail
SumTail -> + Product SumTail | - Product SumTail | EPS
Product -> Unary ProductTail
ProductTail -> * Unary ProductTail | / Unary ProductTail | EPS
Unary -> + Unary | - Unary | Power
Power -> Primary PowerTail
PowerTail -> ^ Unary | EPS
Primary -> IDENTIFIER | INTEGER | FLOAT | ( Expr )
```

The handwritten parser groups repeated statement, sum, and product rules into lists. It displays type names and the contents of optional clauses directly under their parent rules. The printed terminals still appear in source order.

## FIRST and FOLLOW

FIRST lists the tokens that can start a rule. FOLLOW lists the tokens that can appear immediately after it. FIRST(`Primary`), for example, includes `(` because a parenthesized expression can start there. FOLLOW(`Expr`) includes `)` and `;` because an expression can end just before those tokens.

| Rule | FIRST | FOLLOW |
|---|---|---|
| Program | `EOF`, `IDENTIFIER`, `float`, `if`, `int`, `print`, `while` | `$` |
| Statements | `EPS`, `IDENTIFIER`, `float`, `if`, `int`, `print`, `while` | `EOF`, `}` |
| Statement | `IDENTIFIER`, `float`, `if`, `int`, `print`, `while` | `EOF`, `IDENTIFIER`, `float`, `if`, `int`, `print`, `while`, `}` |
| Type | `float`, `int` | `IDENTIFIER` |
| Init | `=`, `EPS` | `;` |
| Block | `{` | `EOF`, `IDENTIFIER`, `else`, `float`, `if`, `int`, `print`, `while`, `}` |
| ElseOpt | `EPS`, `else` | `EOF`, `IDENTIFIER`, `float`, `if`, `int`, `print`, `while`, `}` |
| PrintArg | `(`, `+`, `-`, `FLOAT`, `IDENTIFIER`, `INTEGER`, `STRING` | `)` |
| Expr | `(`, `+`, `-`, `FLOAT`, `IDENTIFIER`, `INTEGER` | `)`, `;` |
| CompareTail | `!=`, `<`, `<=`, `==`, `>`, `>=`, `EPS` | `)`, `;` |
| RelOp | `!=`, `<`, `<=`, `==`, `>`, `>=` | `(`, `+`, `-`, `FLOAT`, `IDENTIFIER`, `INTEGER` |
| Sum | `(`, `+`, `-`, `FLOAT`, `IDENTIFIER`, `INTEGER` | `!=`, `)`, `;`, `<`, `<=`, `==`, `>`, `>=` |
| SumTail | `+`, `-`, `EPS` | `!=`, `)`, `;`, `<`, `<=`, `==`, `>`, `>=` |
| Product | `(`, `+`, `-`, `FLOAT`, `IDENTIFIER`, `INTEGER` | `!=`, `)`, `+`, `-`, `;`, `<`, `<=`, `==`, `>`, `>=` |
| ProductTail | `*`, `/`, `EPS` | `!=`, `)`, `+`, `-`, `;`, `<`, `<=`, `==`, `>`, `>=` |
| Unary | `(`, `+`, `-`, `FLOAT`, `IDENTIFIER`, `INTEGER` | `!=`, `)`, `*`, `+`, `-`, `/`, `;`, `<`, `<=`, `==`, `>`, `>=` |
| Power | `(`, `FLOAT`, `IDENTIFIER`, `INTEGER` | `!=`, `)`, `*`, `+`, `-`, `/`, `;`, `<`, `<=`, `==`, `>`, `>=` |
| PowerTail | `EPS`, `^` | `!=`, `)`, `*`, `+`, `-`, `/`, `;`, `<`, `<=`, `==`, `>`, `>=` |
| Primary | `(`, `FLOAT`, `IDENTIFIER`, `INTEGER` | `!=`, `)`, `*`, `+`, `-`, `/`, `;`, `<`, `<=`, `==`, `>`, `>=`, `^` |

## LL(1) table

Look up the rule and the next token. For example, with `Statement` and `print`, choose `print ( PrintArg ) ;`. Blank cells are syntax errors. Lookaheads that choose the same production share a row. No cell has two different productions.

| Rule | Lookahead | Production |
|---|---|---|
| Program | `EOF`, `IDENTIFIER`, `float`, `if`, `int`, `print`, `while` | `Statements EOF` |
| Statements | `IDENTIFIER`, `float`, `if`, `int`, `print`, `while` | `Statement Statements` |
| Statements | `EOF`, `}` | `EPS` |
| Statement | `float`, `int` | `Type IDENTIFIER Init ;` |
| Statement | `IDENTIFIER` | `IDENTIFIER = Expr ;` |
| Statement | `if` | `if ( Expr ) Block ElseOpt` |
| Statement | `while` | `while ( Expr ) Block` |
| Statement | `print` | `print ( PrintArg ) ;` |
| Type | `int` | `int` |
| Type | `float` | `float` |
| Init | `=` | `= Expr` |
| Init | `;` | `EPS` |
| Block | `{` | `{ Statements }` |
| ElseOpt | `else` | `else Block` |
| ElseOpt | `EOF`, `IDENTIFIER`, `float`, `if`, `int`, `print`, `while`, `}` | `EPS` |
| PrintArg | `STRING` | `STRING` |
| PrintArg | `(`, `+`, `-`, `FLOAT`, `IDENTIFIER`, `INTEGER` | `Expr` |
| Expr | `(`, `+`, `-`, `FLOAT`, `IDENTIFIER`, `INTEGER` | `Sum CompareTail` |
| CompareTail | `!=`, `<`, `<=`, `==`, `>`, `>=` | `RelOp Sum` |
| CompareTail | `)`, `;` | `EPS` |
| RelOp | `==` | `==` |
| RelOp | `!=` | `!=` |
| RelOp | `<` | `<` |
| RelOp | `<=` | `<=` |
| RelOp | `>` | `>` |
| RelOp | `>=` | `>=` |
| Sum | `(`, `+`, `-`, `FLOAT`, `IDENTIFIER`, `INTEGER` | `Product SumTail` |
| SumTail | `+` | `+ Product SumTail` |
| SumTail | `-` | `- Product SumTail` |
| SumTail | `!=`, `)`, `;`, `<`, `<=`, `==`, `>`, `>=` | `EPS` |
| Product | `(`, `+`, `-`, `FLOAT`, `IDENTIFIER`, `INTEGER` | `Unary ProductTail` |
| ProductTail | `*` | `* Unary ProductTail` |
| ProductTail | `/` | `/ Unary ProductTail` |
| ProductTail | `!=`, `)`, `+`, `-`, `;`, `<`, `<=`, `==`, `>`, `>=` | `EPS` |
| Unary | `+` | `+ Unary` |
| Unary | `-` | `- Unary` |
| Unary | `(`, `FLOAT`, `IDENTIFIER`, `INTEGER` | `Power` |
| Power | `(`, `FLOAT`, `IDENTIFIER`, `INTEGER` | `Primary PowerTail` |
| PowerTail | `^` | `^ Unary` |
| PowerTail | `!=`, `)`, `*`, `+`, `-`, `/`, `;`, `<`, `<=`, `==`, `>`, `>=` | `EPS` |
| Primary | `IDENTIFIER` | `IDENTIFIER` |
| Primary | `INTEGER` | `INTEGER` |
| Primary | `FLOAT` | `FLOAT` |
| Primary | `(` | `( Expr )` |

## Error recovery

An expected token is shown as missing if the current token does not match. A missing semicolon can leave the next statement's first token available for the parser. When a statement fails, the parser looks for a semicolon, another statement starter, the closing brace of its current block, or EOF. It reports source locations and shows the partial tree.
