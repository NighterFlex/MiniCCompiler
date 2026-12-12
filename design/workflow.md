# Compiler workflow

```mermaid
flowchart TD
    A["Read the MiniC source file"] --> B["1. Lexical analysis: characters to tokens"]
    B --> C["2. Syntax analysis: tokens to a parse tree"]
    C --> D["3. Semantic analysis: check names and types"]
    D --> E["4. Intermediate code: generate quadruples"]
    E --> F["5. Optimization: simplify quadruples"]
    F --> G["6. Target code generation: build an executable"]
    G --> H["Run the executable and show program output"]
    B -.-> I["Report errors with line and column"]
    C -.-> I
    D -.-> I
    G -.-> I
    B -.-> J["Record identifier spellings in a hash table"]
    D -.-> K["Record program declarations and types"]
```

MiniC combines the course's two language exercises. It uses MiniC's declarations and control flow, along with CalcLang's exponentiation and print statement. The executable produced by the compiler performs the calculations.

The CLI reads a source path and selects the details to display. When the pipeline is complete, `--all` will display every phase and `--lex` will display only the lexical phase. Both commands will compile and run valid input. A compile error prevents the executable from running.
