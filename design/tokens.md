# MiniC token rules

The scanner reads from left to right. A **lexeme** is the exact text it reads, such as `count` or `<=`. A **token** pairs that text with a category and its location. For example, `<=` becomes a `LESS_EQUAL` token.

| Category | Regular expression or spellings | Example |
|---|---|---|
| Word | `[A-Za-z_][A-Za-z0-9_]*` | `count_2` |
| Reserved word | `int`, `float`, `if`, `else`, `while`, `print` | `while` |
| Integer | `[0-9]+` | `42` |
| Float | `[0-9]+\.[0-9]+` | `0.5` |
| Quoted text | `"([^"\\\r\n\x00]|\\["\\ntr])*"` | `"Total"` |
| Arithmetic | `+`, `-`, `*`, `/`, `^` | `^` |
| Assignment | `=` | `=` |
| Comparison | `==`, `!=`, `<`, `<=`, `>`, `>=` | `!=` |
| Punctuation | `(`, `)`, `{`, `}`, `;` | `;` |
| Whitespace | `[ \t\r\n\v\f]+` | A space or newline |
| Line comment | `//[^\r\n]*` | `// a note` |
| Block comment | `/\*([^*]|\*+[^*/])*\*+/` | `/* a note */` |

The scanner reads the whole word before checking the reserved-word table. That makes `print` a keyword and `printTotal` an identifier. It recognizes `<=` as one token by looking one character ahead. A minus sign is its own token, so `-3` produces `MINUS` followed by `INTEGER`. A later phase decides where that sign is allowed.

Whitespace and comments are skipped. Block comments end at the first `*/`. Number spellings such as `.5`, `2.`, `2.4.8`, and `12abc` are reported as lexical errors. An unterminated string ends recovery at the next line. An unterminated block comment reaches the end of the file. The end-of-file token tells the parser when the input ends.

## Scanner transitions

Each state makes a decision based on the next character. An accepting state returns a token when the next character cannot continue that token. The scanner leaves that next character for the following step.

```mermaid
stateDiagram-v2
    [*] --> Start
    Start --> Word: letter or underscore
    Word --> Word: letter, digit, or underscore
    Word --> WordToken: word ends
    Start --> Whole: digit
    Whole --> Whole: digit
    Whole --> Point: dot
    Whole --> IntegerToken: number ends
    Point --> Fraction: digit
    Fraction --> Fraction: digit
    Fraction --> FloatToken: number ends
    Start --> BadNumber: dot followed by digit
    Whole --> BadNumber: letter or underscore
    Point --> BadNumber: other than digit
    Fraction --> BadNumber: dot, letter, or underscore
    Start --> Text: opening quote
    Text --> Text: ordinary character
    Text --> Escape: backslash
    Escape --> Text: valid escape
    Text --> StringToken: closing quote
    Text --> StringError: line break or EOF
    Start --> Slash: slash
    Slash --> LineComment: slash
    Slash --> BlockComment: star
    Slash --> DivisionToken: other character or EOF
```

## Identifier table

The scanner uses a hash table to find each identifier spelling. It records the first line and column and the number of occurrences. For example, `int count = 2;` followed by `print(count);` records two uses of `count`. The semantic analysis phase will use declarations to decide which names are valid and what types they have.
