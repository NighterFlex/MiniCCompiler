# Optimization

The optimizer reads the quadruples from phase 4 and looks for work that can be done during compilation. For `2 + 3 * 4`, it finds a multiplication with two known numbers and calculates `12`. This is called **constant folding**.

Next, it uses `12` wherever that temporary value is needed in the same straight run of instructions. This is called **constant propagation**. The addition now has two known numbers as well, so it can fold to `14`.

| Before optimization | After optimization |
|---|---|
| `(*, 3, 4, t1)` | |
| `(+, 2, t1, t2)` | |
| `(=, t2, -, v1)` | `(=, 14, -, v1)` |
| `(print, v1, -, -)` | `(print, v1, -, -)` |

When an instruction that copies a constant into a temporary has no readers left, the optimizer removes it. Variable assignments and print instructions keep their order. At a jump or a label, the optimizer clears its list of known temporary values so it starts fresh on the next path.

Folding covers integer arithmetic, unary signs, and integer comparisons with values in the signed 32-bit range. Division by zero, results outside that range, and floating-point operations stay in the instruction list.

Use `--ir` for the original list, `--opt` for the simplified list, or `--all` to see both.
