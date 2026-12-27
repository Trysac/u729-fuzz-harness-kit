// Runs a program in a separate process and returns its exit status and output.
#pragma once

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

struct ProcessResult {
  int status;
  std::string output;
};

// Turns the wait status of a finished process into the program's exit code.
inline int exit_code(int status) {
#ifdef _WIN32
  return status;
#else
  return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
#endif
}

#ifdef _WIN32

// Starts `program` with `arguments` directly (no shell), with stdout and stderr redirected to `log`, and waits.
inline int spawn_and_wait(const std::string& program, const std::vector<std::string>& arguments,
                          const std::filesystem::path& log) {
  SECURITY_ATTRIBUTES security{
      .nLength = sizeof(SECURITY_ATTRIBUTES),
      .lpSecurityDescriptor = nullptr,
      .bInheritHandle = TRUE,
  };
  HANDLE output = CreateFileW(log.wstring().c_str(), GENERIC_WRITE, FILE_SHARE_READ, &security, CREATE_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
  if (output == INVALID_HANDLE_VALUE) {
    return -1;
  }
  STARTUPINFOW startup{};
  startup.cb = sizeof(STARTUPINFOW);
  startup.dwFlags = STARTF_USESTDHANDLES;
  startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
  startup.hStdOutput = output;
  startup.hStdError = output;

  std::wstring command_line = L"\"" + std::filesystem::path(program).wstring() + L"\"";
  for (const auto& argument : arguments) {
    command_line += L" \"" + std::filesystem::path(argument).wstring() + L"\"";
  }
  PROCESS_INFORMATION process{};
  const BOOL created =
      CreateProcessW(nullptr, command_line.data(), nullptr, nullptr, TRUE, 0, nullptr, nullptr, &startup, &process);
  CloseHandle(output);
  if (created == FALSE) {
    return -1;
  }
  WaitForSingleObject(process.hProcess, INFINITE);
  DWORD code = 0;
  GetExitCodeProcess(process.hProcess, &code);
  CloseHandle(process.hThread);
  CloseHandle(process.hProcess);
  return static_cast<int>(code);
}

#else

// Starts `program` with `arguments` directly (no shell), with stdout and stderr redirected to `log`, and waits.
inline int spawn_and_wait(const std::string& program, const std::vector<std::string>& arguments,
                          const std::filesystem::path& log) {
  extern char** environ;
  posix_spawn_file_actions_t actions;
  if (posix_spawn_file_actions_init(&actions) != 0) {
    return -1;
  }
  posix_spawn_file_actions_addopen(&actions, STDOUT_FILENO, log.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
  posix_spawn_file_actions_adddup2(&actions, STDOUT_FILENO, STDERR_FILENO);

  std::vector<std::string> words{program};
  words.insert(words.end(), arguments.begin(), arguments.end());
  std::vector<char*> argv;
  argv.reserve(words.size() + 1);
  for (auto& word : words) {
    argv.push_back(word.data());
  }
  argv.push_back(nullptr);

  pid_t pid = 0;
  const int spawned = posix_spawnp(&pid, program.c_str(), &actions, nullptr, argv.data(), environ);
  posix_spawn_file_actions_destroy(&actions);
  if (spawned != 0) {
    return -1;
  }
  int status = 0;
  waitpid(pid, &status, 0);
  return status;
}

#endif

inline ProcessResult run_process(const std::string& program, const std::vector<std::string>& arguments) {
  const auto log = std::filesystem::temp_directory_path() / "fuzzkit_process.log";
  const int status = spawn_and_wait(program, arguments, log);
  std::ifstream input(log, std::ios::binary);
  std::string output{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
  input.close();
  std::filesystem::remove(log);
  return {.status = status, .output = std::move(output)};
}
