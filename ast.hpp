#pragma once
#include <memory>

struct Expr {
  virtual ~Expr() = default;
};
struct Stmt {
  virtual ~Stmt() = default;
};

using ExprPtr = std::unique_ptr<Expr>;
using StmtPtr = std::unique_ptr<Stmt>;

