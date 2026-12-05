#pragma once
#include "lexer.hpp"
#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include "ast.hpp"
#include <memory>

static constexpr const char *RED = "\033[1;31m";
static constexpr const char *RESET = "\033[0m";

class Parser {
  using enum TokenType;
  Lexer lexer;
  Token tok;
  Token prevTok;
  std::vector<std::string> errors;
  std::vector<std::string> lines;

  void advance() {
    prevTok = tok;
    tok = lexer.nextToken();

    while (tok.type == NEWLINE) {
      if (canEndStatement(prevTok.type)) {
        tok.type = SEMICOLON;
        tok.lexeme = ";";
        return;
      }
      tok = lexer.nextToken();
    }
  }

  bool canEndStatement(TokenType t) {
    return t == IDENTIFIER || t == NUMBER || t == FLOAT_LITERAL ||
           t == STRING_LITERAL || t == CHAR_LITERAL || t == TRUE ||
           t == FALSE || t == RPAREN || t == INCREMENT ||
           t == DECREMENT;
  }

public:
  const std::vector<std::string> built_in_modules = {"stdio", "network",
                                                     "math"};
  std::vector<std::string> active_modules;

  Parser(std::string code) : lexer(code) {
    std::stringstream ss(code);
    std::string line;
    while (std::getline(ss, line)) {
      if (!line.empty() && line.back() == '\r') {
        line.pop_back();
      }
      lines.push_back(line);
    }

    tok = Token{END};
    advance();
    prevTok = tok;
  }

  void error(const std::string &msg) {
    const Token &errTok =
        (prevTok.line != 0 && tok.line != prevTok.line) ? prevTok : tok;
    size_t lineNum = errTok.line;

    std::string out = std::string(RED) + "Error on line " +
                      std::to_string(lineNum) + ": " + msg + RESET + "\n";

    if (lineNum > 0 && lineNum <= lines.size()) {
      std::string gutter = "  " + std::to_string(lineNum) + " | ";
      out += gutter + std::string(RED) + lines[lineNum - 1] + RESET + "\n";

      size_t colOffset = (errTok.column > 1) ? (errTok.column - 1) : 0;
      std::string spaces(gutter.size() + colOffset, ' ');

      size_t len = errTok.lexeme.empty() ? 1 : errTok.lexeme.size();
      std::string pointer = "^" + std::string(len - 1, '^');

      out += spaces + std::string(RED) + pointer + RESET;
    }

    errors.push_back(out);
  }

  void skipLine() {
    const Token &errTok =
        (prevTok.line != 0 && tok.line != prevTok.line) ? prevTok : tok;
    size_t errLine = errTok.line;
    while (tok.type != END && tok.line == errLine) {
      advance();
    }
  }

  StmtPtr parseAssign() {
    std::string varName = tok.lexeme;
    advance();

    if (tok.type == INCREMENT || tok.type == DECREMENT) {
      advance();
      return nullptr;
    }

    if (tok.type != ASSIGNMENT) {
      error("Expected '=', '++', or '--' after '" + varName + "'");
      skipLine();
      return nullptr;
    }
    advance();
    if (!parseExpr()) {
      skipLine();
      return nullptr;
    }
    return std::make_unique<Stmt>();
  }

  void parseLibs() {
    Token useTok = tok;
    advance();

    if (tok.type != IDENTIFIER || tok.lexeme.empty()) {
      if (tok.line != useTok.line) {
        error("Missing module name after 'use'");
      } else if (tok.type == NUMBER) {
        error("Unknown module or number-only module '" + tok.lexeme + "'");
        skipLine();
      } else {
        error("Expected module name after 'use', got '" + tok.lexeme + "'");
        skipLine();
      }
      return;
    }

    bool found = false;
    for (const auto &lib : built_in_modules) {
      if (tok.lexeme == lib) {
        found = true;
        active_modules.push_back(lib);
        break;
      }
    }
    if (!found) {
      error("Unknown module '" + tok.lexeme + "'");
    }

    advance();
    while (tok.type == COMMA) {
      const Token commaTok = tok;
      advance();

      if (tok.type != IDENTIFIER || tok.lexeme.empty()) {
        if (tok.line != commaTok.line) {
          error("Expected module name after ','");
        } else {
          error("Expected module name after ',', got '" + tok.lexeme + "'");
          skipLine();
        }
        return;
      }

      bool foundExtra = false;
      for (const auto &lib : built_in_modules) {
        if (tok.lexeme == lib) {
          foundExtra = true;
          active_modules.push_back(lib);
          break;
        }
      }
      if (!foundExtra) {
        error("Unknown module '" + tok.lexeme + "'");
      }

      advance();
    }

    std::sort(active_modules.begin(), active_modules.end());
    active_modules.erase(
        std::unique(active_modules.begin(), active_modules.end()),
        active_modules.end());
  }

  StmtPtr parseStatement() {
    if (tok.type == END) {
      return nullptr;
    }
    StmtPtr stmt;
    if (tok.type == USE) {
      parseLibs();
    } else if /*Add new printing here*/ (
        tok.type == WRITE || tok.type == WRITEF || tok.type == WRITELN) {
      stmt = parseWrite();
    } else if (tok.type == INTEGER || tok.type == FLOAT || tok.type == CHAR ||
               tok.type == BOOL ||
               tok.type == STRING) /*Add new data types here*/ {
      stmt = parseVar();
    } else if (tok.type == IDENTIFIER) {
      stmt = parseAssign();
    } else if (tok.type == IF) {
      stmt = parseIf_ELSE_IF_ELSE();
    } else {
      error("Unexpected token");
      advance();
      skipLine();
    }
    if (tok.type == SEMICOLON) {
      advance();
    }
    return stmt;
  }
  std::vector<StmtPtr> parseBlock() {
    std::vector<StmtPtr> body; // 1. Declare the vector to hold the statements

    if (tok.type != LBRACE) {
      error("Expected '{' to start block");
      skipLine();
      return {};
    }
    advance();
    while (tok.type != RBRACE && tok.type != END) {
      StmtPtr stmt = parseStatement();
      if (stmt) {
        body.push_back(std::move(stmt)); // 2. Save each statement into body
      }
    }
    if (tok.type != RBRACE) {
      error("Missing '} at end of block");
      return {};
    }
    advance();
    return body;
  }

  StmtPtr parseIf_ELSE_IF_ELSE() {
    advance();

    if (!parseExpr()) {
      skipLine();
      return nullptr;
    }
    parseBlock();
    while (tok.type == ELSE) {
      advance();
      if (tok.type == IF) {
        advance();
        if (!parseExpr()) {
          skipLine();
          return nullptr;
        }
        parseBlock();
      } else {
        parseBlock();
        break;
      }
    }
    return std::make_unique<Stmt>();
}

  StmtPtr parseVar() {
    std::string typen = tok.lexeme;
    TokenType vartype = tok.type;
    advance();

    if (tok.type != IDENTIFIER) {
      if (tok.type == NUMBER) {
        error("Variable is number");
        skipLine();
        return nullptr;
      }
      error("Expected a variable after '" + typen + "'");
      skipLine();
      return nullptr;
    }
    advance();
    if (tok.type != ASSIGNMENT) {
      error("Missing assignment '=' keyword");
      skipLine();
      return nullptr;
    }
    advance();

    // [ADD NEW TYPE RULES HERE] -> Check which starting tokens are valid after
    // '=' for each typ
    bool typeMatch = false;
    if (tok.type == LPAREN || tok.type == IDENTIFIER)
      typeMatch = true;
    else if (vartype == INTEGER && (tok.type == NUMBER || tok.type == MINUS))
      typeMatch = true;
    else if (vartype == FLOAT && (tok.type == FLOAT_LITERAL ||
                                  tok.type == NUMBER || tok.type == MINUS))
      typeMatch = true;
    else if (vartype == CHAR && tok.type == CHAR_LITERAL)
      typeMatch = true;
    else if (vartype == BOOL &&
             (tok.type == TRUE || tok.type == FALSE || tok.type == BANG))
      typeMatch = true;
    else if (vartype == STRING && tok.type == STRING_LITERAL)
      typeMatch = true;

    if (!typeMatch) {
      error("Value does not match variable type '" + typen + "'");
      skipLine();
      return nullptr;
    }

    // 5. Parse the full expression
    if (!parseExpr()) {
      skipLine();
      return nullptr;
    }
    return std::make_unique<Stmt>();
}

  ExprPtr parsePrimary() {

    if (tok.type == MINUS || tok.type == BANG){
        advance();
        return parsePrimary();
    }

    if (tok.type == STRING_LITERAL || tok.type == CHAR_LITERAL ||
        tok.type == NUMBER || tok.type == FLOAT_LITERAL || tok.type == TRUE ||
        tok.type == FALSE || tok.type == IDENTIFIER) {
      advance();
      return std::make_unique<Expr>();
    }

    if (tok.type == LPAREN) {
      advance();
      if (!parseExpr())
        return nullptr;
      if (tok.type != RPAREN) {
        error("Missing ')' in expression");
        return nullptr;
      }
      advance();
      return std::make_unique<Expr>();
    }

    error("Expected a value or expression");
    return nullptr;
  }

  ExprPtr parseExpr() {
    if (!parsePrimary())
      return nullptr;

    while (tok.type == PLUS || tok.type == MINUS ||
           tok.type == MULTIPLICATION || tok.type == DIVISION ||
           tok.type == POWER || tok.type == EQUAL_EQUAL ||
           tok.type == NOT_EQUAL || tok.type == BIGGERTHAN ||
           tok.type == SMALLERTHAN || tok.type == BIGGERTHAN_EQUAL ||
           tok.type == SMALLERTHAN_EQUAL || tok.type == AND || tok.type == OR) {
      advance();
      if (!parsePrimary())
        return nullptr;
    }

    return std::make_unique<Expr>();
  }

  StmtPtr parseWrite() {
    std::string writer = "write";
    if (tok.type == WRITELN) {
      writer = "writeln";
    } else if (tok.type == WRITEF) {
      writer = "writef";
    }

    advance();

    if (tok.type == LPAREN) {
      advance();

      if (tok.type == RPAREN) {
        if (writer == "writef") {
          error("'writef()' requires at least a format string inside");
        }
        advance();
        return nullptr;
      }

      if (!parseExpr()) {
        skipLine();
        return nullptr;
      }

      while (tok.type == COMMA) {
        advance();
        if (!parseExpr()) {
          skipLine();
          return nullptr;
        }
      }
    } else {
      error("Missing '(' after '" + writer + "'");
      skipLine();
      return nullptr;
    }

    if (tok.type == RPAREN) {
      advance();
    } else {
      error("Missing ')' at end of '" + writer + "(...)'");
      skipLine();
    }
    return std::make_unique<Stmt>();
  }

    std::vector<StmtPtr> parse() {
    std::vector<StmtPtr> program; // 1. Declare the vector for the whole file

    while (tok.type != END) {
      StmtPtr stmt = parseStatement();
      if (stmt) {
        program.push_back(std::move(stmt)); // 2. Save each valid statement
      }
    }

    if (!errors.empty()) {
      std::string allErrors;
      for (const auto &err : errors) {
        allErrors += err + "\n";
      }
      throw std::runtime_error(allErrors);
    }

    return program; // 3. Return the full list of AST statements
  }

};
