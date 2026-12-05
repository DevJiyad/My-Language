#include <cctype>
#include <iostream>
#include <string>

#pragma once

#include <cstdint>

enum class TokenType : uint8_t {
  // Operators
  PLUS,           // +
  MINUS,          // -
  ASSIGNMENT,     // =
  MULTIPLICATION, // *
  POWER,          // **
  DIVISION,       // /
  BANG,           // !

  // Comparisons
  BIGGERTHAN,        // >
  SMALLERTHAN,       // <
  BIGGERTHAN_EQUAL,  // >=
  SMALLERTHAN_EQUAL, // <=
  EQUAL_EQUAL,       // ==
  NOT_EQUAL,         // !=

  // Punctuation & Delimiters
  LPAREN,    // (
  RPAREN,    // )
  LBRACE,    // {
  RBRACE,    // }
  COLON,     // :
  COMMA,     // ,
  DOT,       // .
  NEWLINE,   // \n
  SEMICOLON, // ;
             // Keywords
  WRITE,     // write
  WRITELN,   // writeln
  WRITEF,    // writef
  DO,        // do
  INTEGER,   // int
  BOOL,      // bool
  TRUE,      // true
  FALSE,     // false
  FLOAT,     // float
  SWITCH,    // switch
  EXCEPT,    // except
  CASE,      // case
  RETURN,    // return
  IF,        // if
  ELSE,      // else
  STRING,    // string
  CHAR,      // char
  VOID,      // void
  AND,       // and
  OR,        // or
  USE,       // use
  INCREMENT, // ++
  DECREMENT, // --

  // Literals & Identifiers
  NUMBER,         // 123
  FLOAT_LITERAL,  // 3.14
  IDENTIFIER,     // variable or function names
  STRING_LITERAL, // "hello"
  CHAR_LITERAL,   // 'h'

  // End of File/Input
  END
};

struct Token {
  TokenType type;
  int value = 0;
  std::string lexeme = ""; // or text = ""
  size_t line = 1;
  size_t column = 0;
};

class Lexer {
  using enum TokenType;
  std::string src = "";
  size_t pos = 0;
  size_t line = 1;
  size_t column = 1;
  size_t start_col = 1;

  Token token(TokenType type, std::string lexeme = "", int value = 0) {
    return Token{type, value, lexeme, line, start_col};
  }

public:
  Lexer(std::string input) : src(input) {}
  // Grabs the current character
  char peek() const {
    if (pos >= src.size())
      return '\0'; // returns in end of text
    return src[pos];
  }
  // Grabs the current character and moves pos forward by 1
  char advance() {
    if (pos >= src.size())
      return '\0';
    char c = src[pos++];
    if (c == '\n') {
      line += 1;
      column = 1;
    } else {
      column += 1;
    }
    return c;
  }
  Token nextToken() {
    // Filter horizontal spaces and comments (//, #, ;) — keep '\n' for NEWLINE
    // token
    while (pos < src.size()) {
      char c = peek();
      if (c == ' ' || c == '\t' || c == '\r') {
        advance();
      } else if (c == '#') {
        while (pos < src.size() && peek() != '\n')
          advance();
      } else if (c == '/' && (pos + 1 < src.size() && src[pos + 1] == '/')) {
        while (pos < src.size() && peek() != '\n')
          advance();
      } else {
        break;
      }
    }
    start_col = column;

    if (peek() == '\n') {
      Token tok = token(TokenType::NEWLINE, "\n");
      advance();
      return tok;
    }

    // Checks if the position currently bigger or equals to source size
    // if yes it ends
    if (pos >= src.size()) {
      return token(END);
    }

    if (peek() == ';') {
      advance();
      return token(SEMICOLON, ";");
    }
    // check for * in multiplication or ** in power
    if (peek() == '*') {
      advance();
      if (peek() == '*') {
        advance();
        return token(POWER, "**");
      }
      return token(MULTIPLICATION, "*");
    }

    // Check for Lparen and Rparen
    if (peek() == '(') {
      advance();
      return token(LPAREN, "(");
    }
    if (peek() == ')') {
      advance();
      return token(RPAREN, ")");
    }
    if (peek() == '+') {
      advance();
      if (peek() == '+') {
        advance();
        return token(INCREMENT, "++");
      }
      return token(PLUS, "+");
    }

    if (peek() == '-') {
      advance();
      if (peek() == '-') {
        advance();
        return token(DECREMENT, "--");
      }
      return token(MINUS, "-");
    }
    if (peek() == '"') {
      advance();
      std::string strVal = "";
      while (pos < src.size() && peek() != '"') {
        if (peek() == '\\' && (pos + 1 < src.size())) {
          advance(); // skip '\'
          char nextChar = advance();
          if (nextChar == 'n')
            strVal += '\n';
          else if (nextChar == 't')
            strVal += '\t';
          else if (nextChar == '"')
            strVal += '"';
          else if (nextChar == '\\')
            strVal += '\\';
          else if (nextChar == 'b')
            strVal += '\b';
          else if (nextChar == 'r')
            strVal += '\r';
          else if (nextChar == '0')
            strVal += '\0';
          else if (nextChar == '\'')
            strVal += '\'';
          else
            strVal += nextChar;
        } else {
          strVal += advance();
        }
      }
      // If we hit the end of the file without finding a closing '"'
      if (pos >= src.size()) {
        std::cerr << "Syntax Error on line " << line
                  << ": Unterminated string literal\n";
        return token(END);
      }
      advance();
      return token(STRING_LITERAL, "\"" + strVal + "\"");
    }

      if (peek() == '\'') {
        advance(); // 1. skip opening '\''
        char charVal = '\0';

        // 2. Read EITHER an escaped char ('\n') OR a normal char ('a')
        if (peek() == '\\' && (pos + 1 < src.size())) {
          advance(); // skip '\'
          char nextChar = advance();
          if (nextChar == 'n')
            charVal = '\n';
          else if (nextChar == 't')
            charVal = '\t';
          else if (nextChar == 'b')
            charVal = '\b';
          else if (nextChar == 'r')
            charVal = '\r';
          else if (nextChar == '0')
            charVal = '\0';
          else if (nextChar == '\'')
            charVal = '\'';
          else if (nextChar == '\\')
            charVal = '\\';
          else
            charVal = nextChar;
        } else {
          charVal = advance();
        }
        // 3. Check and eat the closing '\''
        if (peek() == '\'') {
          advance(); // eat closing '\''
          return token(CHAR_LITERAL, "'" + std::string(1, charVal) + "'",
                       static_cast<int>(charVal));
        }

        // Fallback if closing '\'' wasn't there
        return token(END);
      }

      // grabs keywords (do, int, write, writeln, writef) — AND any other
      // IDENTIFIER
      if (std::isalpha(static_cast<unsigned char>(peek())) || peek() == '_') {
        std::string word = "";

        while (std::isalnum(static_cast<unsigned char>(peek())) ||
               peek() == '_') {
          word += advance();
        }

        if (word == "do") {
          return token(DO, word);
        } else if (word == "string") {
          return token(STRING, word);
        } else if (word == "int") {
          return token(INTEGER, word);
        } else if (word == "write") {
          return token(WRITE, word);
        } else if (word == "char") {
          return token(CHAR, word);
        } else if (word == "use") {
          return token(USE, word);
        }

        else if (word == "writeln") {
          return token(WRITELN, word);
        } else if (word == "float") {
          return token(FLOAT, word);
        } else if (word == "bool") {
          return token(BOOL, word);
        } else if (word == "true") {
          return token(TRUE, word);
        } else if (word == "return") {
          return token(RETURN, word);
        } else if (word == "false") {
          return token(FALSE, word);
        } else if (word == "writef") {
          return token(WRITEF, word);
        } else if (word == "switch") {
          return token(SWITCH, word);
        } else if (word == "case") {
          return token(CASE, word);
        } else if (word == "except") {
          return token(EXCEPT, word);
        } else if (word == "and") {
          return token(AND, word);
        } else if (word == "or") {
          return token(OR, word);
        } else if (word == "if") {
          return token(IF, word);
        } else if (word == "else") {
          return token(ELSE, word);
        } else if (word == "void") {
          return token(VOID, word);
        }
        // If it's not a keyword, it's a variable/function name!
        return token(IDENTIFIER, word);
      }

      if (peek() == '{') {
        advance();
        return token(LBRACE, "{");
      }
      if (peek() == '}') {
        advance();
        return token(RBRACE, "}");
      }
      if (peek() == ':') {
        advance();
        return token(COLON, ":");
      }
      if (peek() == ',') {
        advance();
        return token(COMMA, ",");
      }
      if (peek() == '.') {
        advance();
        return token(DOT, ".");
      }

      if (peek() == '>') {
        advance();
        if (peek() == '=') {
          advance();
          return token(BIGGERTHAN_EQUAL, ">=");
        }
        return token(BIGGERTHAN, ">");
      }

      if (peek() == '<') {
        advance();
        if (peek() == '=') {
          advance();
          return token(SMALLERTHAN_EQUAL, "<=");
        }
        return token(SMALLERTHAN, "<");
      }

      if (peek() == '=') {
        advance();
        if (peek() == '=') {
          advance();
          return token(EQUAL_EQUAL, "==");
        }
        return token(ASSIGNMENT, "=");
      }

      if (peek() == '!') {
        advance();
        if (peek() == '=') {
          advance();
          return token(NOT_EQUAL, "!=");
        }
        return token(BANG, "!");
      }

      if (peek() == '/') {
        advance();
        return token(DIVISION, "/");
      }

      if (std::isdigit(static_cast<unsigned char>(peek()))) {
        std::string numStr = "";
        bool isFloat = false;

        while (std::isdigit(static_cast<unsigned char>(peek()))) {
          numStr += advance();
        }

        if (peek() == '.') {
          isFloat = true;
          numStr += advance();
          while (std::isdigit(static_cast<unsigned char>(peek()))) {
            numStr += advance();
          }
        }
        if (isFloat) {
          return token(FLOAT_LITERAL, numStr);
        }
        return token(NUMBER, numStr, std::stoi(numStr));
      }

      // Return END if there is an unrecognized character
      advance();
      return Token{END, 0, "", line};
  };
};