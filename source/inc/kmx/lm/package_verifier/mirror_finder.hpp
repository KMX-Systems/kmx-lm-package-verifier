//  Copyright (c) 2026 - present KMX Systems. All rights reserved.
/// @file include/kmx/lm/package_verifier/mirror_finder.hpp
/// @copyright KMX Systems

#pragma once

#ifndef PCH
    #include <string>
    #include <vector>
#endif

namespace kmx::lm::package_verifier
{

    /// @brief Discovers Mint and Ubuntu mirrors and resolves the Ubuntu base
    ///        codename for a given Linux Mint release entirely at runtime.
    ///
    /// The Ubuntu codename is derived by fetching @c mintsources.conf from the
    /// official @c linuxmint/mintsources GitHub repository and reading the
    /// @c base_codename= field.  No static lookup table is used.
    class mirror_finder
    {
    public:
        /// @brief Constructs a @ref mirror_finder for the given Mint release.
        /// @param mint_codename  Distribution codename, e.g. @c "zena".
        /// @throws std::invalid_argument if @p mint_codename contains characters
        ///         other than lowercase ASCII letters.
        explicit mirror_finder(std::string mint_codename);

        /// @brief Fetches @c mintsources.conf from GitHub and returns the Ubuntu base codename.
        /// @return Ubuntu codename string, e.g. @c "noble".
        /// @throws std::runtime_error if the codename cannot be resolved.
        [[nodiscard]] std::string resolve_ubuntu_codename() const;

        /// @brief Returns a deduplicated, ordered list of Linux Mint package mirrors.
        ///
        /// @c packages.linuxmint.com is always placed first.  Additional mirrors
        /// are scraped from @c linuxmint.com/mirrors.php.
        /// @param custom_mirror  If non-empty, returned as the sole entry.
        [[nodiscard]] std::vector<std::string> get_mint_mirrors(const std::string& custom_mirror = {}) const;

        /// @brief Returns a deduplicated, ordered list of Ubuntu package mirrors.
        ///
        /// Discovers mirrors by fetching the @c http://mirrors.ubuntu.com/ directory
        /// index, parsing all per-country @c XX.txt file links, and fetching each
        /// file to collect mirror base URLs.  @c archive.ubuntu.com is always first.
        ///
        /// @note Mirror base URLs are codename-agnostic.  @p ubuntu_codename is
        ///       applied by @ref package_downloader when constructing the
        ///       @c dists/<ubuntu_codename>/... package index path.
        /// @param ubuntu_codename  Ubuntu base codename from @ref resolve_ubuntu_codename.
        /// @param custom_mirror    If non-empty, returned as the sole entry.
        [[nodiscard]] std::vector<std::string> get_ubuntu_mirrors(const std::string& ubuntu_codename,
                                                                  const std::string& custom_mirror = {}) const;

        /// @brief Returns the Linux Mint codename supplied at construction.
        [[nodiscard]] const std::string& mint_codename() const noexcept { return mint_codename_; }

    private:
        std::string mint_codename_;

        /// @brief Returns @c true iff @p codename consists solely of lowercase ASCII letters.
        [[nodiscard]] static bool is_valid_codename(const std::string& codename) noexcept;

        /// @brief Parses a @c key=value field from a mintsources.conf-style text.
        /// @return Trimmed value string, or an empty string if the key is absent.
        [[nodiscard]] static std::string parse_conf_field(const std::string& conf, const std::string& key);
    };

} // namespace kmx::lm::package_verifier
