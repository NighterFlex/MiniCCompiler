# Semantic analysis

The parser checks whether a statement has the right shape. Semantic analysis checks what its names and types mean. For example, `print(missing);` has the right shape, but it fails if there is no visible declaration of `missing`.

## Names and scopes

A scope tells us where a variable can be used. The whole file is scope `0`. Each control-flow body has its own scope. The checker starts looking in the current scope and then looks outward. Each scope uses a hash table for this lookup.

A variable must be declared before it is used. Two declarations of the same name in the same scope are an error. An inner scope can reuse an outer name, and references inside that scope pick the inner declaration. The initializer can use names that were already visible, because the new declaration is inserted after checking its initializer. A declaration without an initializer has a default value of zero.

The symbol table gives each declaration a number such as `#1`. In `examples/semantic.mc`, the outer `count` is `#1` and the inner `count` is `#3`. The checked-token table shows which one each reference uses.

## Types

| Code | Type rule |
|---|---|
| Arithmetic `+`, `-`, `*`, `/` | Two `int` operands give an `int`. If either operand is `float`, the result is `float`. Integer division discards the fractional part. |
| Unary `+` or `-` | Keeps the operand's type. |
| Exponentiation `^` | Gives a `float` so negative exponents can have fractional results. |
| Comparisons | Give an `int`, with `1` for true and `0` for false. |
| `if` and `while` conditions | Accept numbers. Zero is false and nonzero is true. |
| Assignment and initialization | An `int` can go into a `float`. Storing a `float` in an `int` is an error. |
| `print` | Accepts a numeric expression or one quoted string. The grammar limits strings to direct `print` arguments. |

The checker attaches types to the tokens and reports source positions for any errors. The compiler can show these types before it generates code.
