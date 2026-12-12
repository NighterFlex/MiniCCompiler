# Predictive and shift-reduce comparison

Both traces use the complete input in [parser-expression.mc](../examples/parser-expression.mc).

~~~text
print(2 + 3 * 4);
~~~

## Predictive parse

Run the MiniC parser on the sample file.

~~~powershell
.\compiler.exe examples\parser-expression.mc --parse
~~~

The parser begins at the program rule. It reads `print` and chooses a print statement. Inside the parentheses, it builds a sum whose first product contains `2` and whose second product contains `3 * 4`. Here is the expression portion of the tree with the intermediate labels left out.

~~~text
Sum
  Product: 2
  PLUS: +
  Product: 3 * 4
~~~

## Shift-reduce trace

A shift moves a token onto the stack. A reduction replaces items on the stack with the grammar rule they form. For this example, we only need the print rule and the expression rules for addition and multiplication. This small bottom-up grammar can use left-recursive rules directly.

~~~text
P -> print ( E ) ; EOF
E -> E + T | T
T -> T * F | F
F -> INTEGER
~~~

Each stack below shows the result of the action. The rightmost item is the top.

| Action | Stack after action | Next input |
|---|---|---|
| Shift print | `print` | `(` |
| Shift ( | `print (` | `2` |
| Shift 2 | `print ( 2` | `+` |
| Reduce 2 to F | `print ( F` | `+` |
| Reduce F to T | `print ( T` | `+` |
| Reduce T to E | `print ( E` | `+` |
| Shift + | `print ( E +` | `3` |
| Shift 3 | `print ( E + 3` | `*` |
| Reduce 3 to F | `print ( E + F` | `*` |
| Reduce F to T | `print ( E + T` | `*` |
| Shift * | `print ( E + T *` | `4` |
| Shift 4 | `print ( E + T * 4` | `)` |
| Reduce 4 to F | `print ( E + T * F` | `)` |
| Reduce T * F to T | `print ( E + T` | `)` |
| Reduce E + T to E | `print ( E` | `)` |
| Shift ) | `print ( E )` | `;` |
| Shift ; | `print ( E ) ;` | `EOF` |
| Shift EOF | `print ( E ) ; EOF` | `$` |
| Reduce the print statement to P | `P` | `$` |
| Accept | `P` | `$` |

When the next token is `*`, the trace shifts it so the product can finish. Both methods group the input as `2 + (3 * 4)`.
