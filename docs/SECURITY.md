# Security

## Defended

The library treats fuzz inputs and corpus files as untrusted data. `fuzzkit::Reader` checks remaining length before every read: a short `read<T>()` returns 0, sets `exhausted()`, and does not advance; `read_bytes` and `read_string` return at most the requested and available bytes and never read past the buffer. `pick` throws `std::invalid_argument("cannot pick from an empty container")` on an empty container. The dictionary parser validates line syntax and throws `DictionaryError` with the line number for empty lines, missing quotes, malformed escapes, invalid hex, and unexpected non-quoted tokens. `deduplicate` rejects a missing or non-directory path and operates on immediate regular files. `replay_driver` checks all supplied paths before running and returns 2 for a missing path.

## Not defended

The library is not a sandbox. `replay_driver` executes the supplied callback in the same process; a crash or memory corruption inside the callback is not caught. There are no explicit limits on file size, number of corpus files, dictionary line length, or recursive directory depth: `hash_file` and `replay_driver` load complete files into memory, and replay directory traversal is recursive. FNV-1a is not cryptographic; `deduplicate` deletes files whose hash is already seen and compares only hashes, so a hash collision can remove distinct content. The library does not log input contents, but `replay_driver` writes missing paths to `std::cerr` and a count to the supplied output stream.
