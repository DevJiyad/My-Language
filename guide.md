# Lopd Lexer & Parser Guide

## 1. How Your Compiler Runs
1. **`lexer.hpp`** reads raw text from `test.txt` character-by-character and turns it into `Token` objects (`NUMBER`, `IDENTIFIER`, `STRING`, etc.).
2. **`parser.hpp`** pulls tokens one by one using `advance()` and checks that they follow your language's grammar rules.
3. **Automatic Semicolons:** When `advance()` sees a `\n` right after a complete value or `)`, it silently turns that newline into a `SEMICOLON` token so statements end automatically.

---

## 2. How to Add a New Data Type (3-Step Checklist)
Whenever you add a new type (like `string` or `double`), update these 3 places:

1. **`lexer.hpp` (`TokenType` & `nextToken`)**
   * Add the keyword token (e.g., `STRING`) and its literal token (e.g., `STRING_LITERAL`) to `enum class TokenType`.
   * Map the keyword word (e.g., `else if (word == "string") return token(STRING, word);`) inside `nextToken()`.
2. **`parser.hpp` (`parseStatement`)**
   * Add `tok.type == STRING` to the `else if` condition that calls `parseVar()`.
3. **`parser.hpp` (`parseVar` & `parsePrimary`)**
   * Add `else if (vartype == STRING && tok.type == STRING_LITERAL) typeMatch = true;` inside `parseVar()`.
   * Make sure its literal token (`STRING_LITERAL`) is allowed inside `parsePrimary()`.

---

## 3. Where Every Feature Lives in `parser.hpp`
* **`advance()` & `canEndStatement()`** — Handles newlines and automatic statement endings.
* **`error()` & `skipLine()`** — Prints red error messages with line numbers and `^^^` pointers, then skips broken code to keep checking the rest of the file.
* **`parseLibs()`** — Handles `use stdio, math` and checks against `built_in_modules`.
* **`parseVar()`** — Handles variable declarations (`int x = 10`) and checks `typeMatch`.
* **`parseAssign()`** — Handles updates (`x = 20`, `x++`, `x--`).
* **`parseIf_ELSE_IF_ELSE()` & `parseBlock()`** — Handles `if`, `else if`, `else`, and `{ ... }` blocks.
* **`parseWrite()`** — Handles `write(...)`, `writeln(...)`, and `writef(...)`.
* **`parsePrimary()` & `parseExpr()`** — Handles values, unary operators (`-`, `!`), parentheses `( ... )`, and math/logic operators (`+`, `-`, `*`, `/`, `**`, `==`, `and`, `or`).
