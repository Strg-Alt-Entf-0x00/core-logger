# Changelog

Notable project changes are recorded here. Entries remain under `Unreleased`
until included in a versioned release.

## [Unreleased]

### Added

- Automated logger tests and an installed-package consumer check.
- x86, x64, and ARM64 build targets and ZIP packages.
- Optional JSON-enabled CI validation.

### Changed

- Standardize architecture-specific builds, testing, installation, and packaging.
- Report file I/O and formatting failures instead of silently disabling output.
- Format long messages without truncating them.
- Refresh user documentation to match the public API and supported build options.
- Use the PolyForm Noncommercial License 1.0.0 consistently.

## [0.9.0]

### Added

- Header-only C++20 logging with TRACE through CRITICAL levels, source-location
  helpers, conditional macros, and printf-style formatting.
- Thread-safe logger configuration, optional colored console output, and
  size-based file rotation.
- Optional JSON logging through yyjson and an installable CMake package.

