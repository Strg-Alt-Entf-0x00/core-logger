# Changelog

Notable project changes are recorded here. Entries remain under `Unreleased`
until included in a versioned release.

## [Unreleased]

### Changed

- Standardize the build, example compilation, installation, and CI workflow.
- Use the PolyForm Noncommercial License 1.0.0 consistently.

## [0.9.0]

### Added

- Header-only C++20 logging with TRACE through CRITICAL levels, source-location
  helpers, conditional macros, and printf-style formatting.
- Thread-safe logger configuration, optional colored console output, and
  size-based file rotation.
- Optional JSON logging through yyjson and an installable CMake package.

### Changed

- Replaced the legacy `AI_LOG_*` macro names with the `LOG_*` API.
