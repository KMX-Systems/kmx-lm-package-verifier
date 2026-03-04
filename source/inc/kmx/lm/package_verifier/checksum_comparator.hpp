//  Copyright (c) 2026 - present KMX Systems. All rights reserved.
/// @file include/kmx/lm/package_verifier/checksum_comparator.hpp
/// @copyright KMX Systems

#pragma once

#include "kmx/lm/package_verifier/types.hpp"

#ifndef PCH
    #include <string>
    #include <utility>
    #include <vector>
#endif

namespace kmx::lm::package_verifier
{

    /// @brief Compares SHA-256 checksums for the same package across multiple
    ///        mirrors and writes two output files per invocation.
    ///
    /// Output files written by @ref generate_reports:
    ///   - @c <os_name>_packages.csv   — full inventory (name, version, sha256, mirror)
    ///   - @c <os_name>_mismatches.txt — packages whose checksum differs across mirrors
    class checksum_comparator
    {
    public:
        checksum_comparator() = default;

        /// @brief Writes the CSV inventory and mismatch report.
        /// @param os_name        Filename prefix (e.g. @c "linux_mint", @c "ubuntu").
        /// @param mirror_results Per-mirror package maps collected from async downloads.
        void generate_reports(const std::string& os_name, const mirror_results_t& mirror_results) const;
    };

} // namespace kmx::lm::package_verifier
