//  Copyright (c) 2025 - present KMX Systems. All rights reserved.
/// @file include/kmx/lm/package_verifier/package_downloader.hpp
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

    /// @brief Downloads and decompresses Debian APT @c Packages.gz index files.
    ///
    /// @ref fetch performs a conditional GET (re-downloads only when the server
    /// copy is newer than the local cache) and delegates gzip parsing directly to
    /// @ref package_parser.
    ///
    /// @ref fetch_all executes mirror downloads with a fixed-size worker pool,
    /// keeping concurrency bounded and memory usage stable even for very large
    /// mirror sets.
    class package_downloader
    {
    public:
        /// @brief Constructs a @ref package_downloader.
        /// @param max_concurrent  Maximum simultaneous downloads in flight.
        explicit package_downloader(unsigned int max_concurrent = 16);

        /// @brief Downloads, decompresses, and parses the @c Packages.gz at @p repo_url.
        ///
        /// Uses a @c /tmp cache with a conditional GET so the file is only
        /// re-fetched when the remote copy is newer.
        /// @param repo_url  URL of the @c Packages.gz to fetch.
        /// @return Parsed package map, or an empty map on any error.
        [[nodiscard]] static package_map_t fetch(const std::string& repo_url);

        /// @brief Downloads all mirrors using a fixed number of worker threads.
        ///
        /// The @c Packages.gz URL is constructed as:
        /// @code
        ///   <mirror>/dists/<codename>/<component>/binary-<arch>/Packages.gz
        /// @endcode
        /// @param mirrors      List of mirror base URLs.
        /// @param codename     Distribution codename (e.g. @c "zena", @c "noble").
        /// @param component    Repository component (e.g. @c "main").
        /// @param architecture Target architecture (default @c "amd64").
        /// @param on_progress  Optional callback invoked after each task completes.
        /// @return One result pair per mirror (same order as input).
        [[nodiscard]] mirror_results_t fetch_all(const std::vector<std::string>& mirrors, const std::string& codename,
                                                 const std::string& component, const std::string& architecture = "amd64",
                                                 progress_callback_t on_progress = {}) const;

    private:
        unsigned int max_concurrent_;

        /// @brief Returns a deterministic local cache path under @c /tmp for @p url.
        [[nodiscard]] static std::string cache_path_for(const std::string& url);
    };

} // namespace kmx::lm::package_verifier
