# Intermediate code generation

The compiler has already checked the tree for syntax, variable names, and types. This phase turns that tree into a list of small instructions called three-address code. Each instruction is shown as a quadruple, which is a row with four slots.

| Slot | What it holds |
|---|---|
| Operation | What to do |
| First input | The first value used by the operation |
| Second input | The second value used by the operation, if there is one |
| Result | The place to store the result or the label to jump to |

For `int answer = 2 + 3 * 4;` followed by `print(answer);`, the compiler prints these rows.

~~~text
(*, 3, 4, t1)
(+, 2, t1, t2)
(=, t2, -, v1)
(print, v1, -, -)
~~~

`t1` holds the product. `t2` holds the sum. `v1` is the variable with symbol ID `#1` in the semantic table. A dash marks a slot the instruction does not use. A local variable and a global variable with the same name get different symbol IDs and therefore different addresses.

An `int_to_float` row converts an integer before using it in a floating-point calculation or storing it in a `float` variable. A `label` row marks a place in the instruction list. `if_false` jumps to a label when its input is zero. `goto` always jumps. For a `while` loop, the back jump goes to the label before the condition so the condition is checked again.

Run `.\compiler.exe examples\intermediate.mc --ir` from the project folder to see the arithmetic example.
