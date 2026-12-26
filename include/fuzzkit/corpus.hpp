/// @file
/// @brief Seed corpus deduplication and hashing.
#pragma once

#include <cstddef>
#include <filesystem>
#include <span>
#include <string>

namespace fuzzkit {

/// @brief Computes a deterministic 64-bit hash of data (FNV-1a).
/// @param data Input bytes.
/// @return 16 hexadecimal characters.
[[nodiscard]] std::string hash_bytes(std::span<const std::byte> data);

/// @brief Computes the hash of a file's contents.
/// @param file Path to a regular file.
/// @return The same hash as hash_bytes on the file's contents.
/// @throws std::runtime_error on I/O failure.
[[nodiscard]] std::string hash_file(const std::filesystem::path& file);

/// @brief Removes duplicate files in a directory and renames remaining files to their hash.
/// @param directory Directory to process (non-recursive).
/// @throws std::runtime_error on I/O failure.
void deduplicate(const std::filesystem::path& directory);

}  // namespace fuzzkit
