// Runs a program in a separate process and returns its exit status and output.
#pragma once

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#ifndef _WIN32
#include <sys/wait.h>
#endif

struct ProcessResult {
  int status;
  std::string output;
};

// Turns the value returned by std::system into the program's exit code.
inline int exit_code(int status) {
#ifdef _WIN32
  return status;
#else
  return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
#endif
}

inline ProcessResult run_process(const std::string& program, const std::vector<std::string>& arguments) {
  const auto log = std::filesystem::temp_directory_path() / "fuzzkit_process.log";
  std::string command = '"' + program + '"';
  for (const auto& argument : arguments) {
    command += " \"" + argument + '"';
  }
  command += " > \"" + log.string() + "\" 2>&1";
#ifdef _WIN32
  command = '"' + command + '"';  // cmd.exe removes the outer pair of quotes
#endif
  // The tests are single-threaded and every word of the command comes from the build or from the test.
  const int status =
      std::system(command.c_str());  // NOLINT(cert-env33-c,concurrency-mt-unsafe,bugprone-command-processor)
  std::ifstream input(log, std::ios::binary);
  std::string output{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
  input.close();
  std::filesystem::remove(log);
  return {.status = status, .output = std::move(output)};
}
