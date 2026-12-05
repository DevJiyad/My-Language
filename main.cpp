#include "RFile.cpp"
#include "parser.hpp"
#include <iostream>
#include <string>

int main() {
  std::string code;
  RFile("test.txt", code);

  try {
    Parser parser(code);
    parser.parse();
    std::cout << "Success! Code is valid.\n";
  } catch (const std::exception &e) {
    std::cerr << e.what() << "\n";
    return 1;
  }

  return 0;
}
