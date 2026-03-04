//  Copyright (c) 2026 - present KMX Systems. All rights reserved.
/// @file include/kmx/lm/package_verifier/types.hpp
/// @copyright KMX Systems

#pragma once

#ifndef PCH
    #include <array>
    #include <cstddef>
    #include <functional>
    #include <string>
    #include <unordered_map>
    #include <utility>
    #include <vector>
#endif

/// @namespace kmx::lm::package_verifier
/// @brief Root namespace for the Linux Mint checksum verification tool.
namespace kmx::lm::package_verifier
{

    /// @brief Holds the normalized package metadata stored per unique key.
    struct package_info
    {
        /// Hex-encoded SHA-256 digest (64 lowercase hex chars).
        std::array<char, 64u> sha256 {};
    };

    /// @brief Maps each @c "name::version" key to its @ref package_info.
    using package_map_t = std::unordered_map<std::string, package_info>;

    /// @brief One mirror URL and the parsed package map from that mirror.
    using mirror_result_t = std::pair<std::string, package_map_t>;

    /// @brief Collection of mirror results.
    using mirror_results_t = std::vector<mirror_result_t>;

    /// @brief Callback invoked once per completed mirror download.
    /// @param url   URL of the @c Packages.gz that was fetched.
    /// @param count Number of packages parsed from that index.
    using progress_callback_t = std::function<void(const std::string& url, std::size_t count)>;

} // namespace kmx::lm::package_verifier
