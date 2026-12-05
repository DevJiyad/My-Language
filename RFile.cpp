#pragma once
#include <fstream>
#include <iostream>
#include <string>

void RFile(const std::string &filename, std::string &outBuffer) {
  std::ifstream file(filename, std::ios::binary | std::ios::ate);
  if (!file.is_open()) {
    std::cerr << "Error: Could not open " << filename << '\n';
    return;
  }
  outBuffer.resize(file.tellg()); // Allocate exact file size once
  file.seekg(0);
  file.read(outBuffer.data(), outBuffer.size()); // Read whole file
}
