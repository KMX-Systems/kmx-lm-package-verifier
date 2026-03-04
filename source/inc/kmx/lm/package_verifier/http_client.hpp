//  Copyright (c) 2026 - present KMX Systems. All rights reserved.
/// @file include/kmx/lm/package_verifier/http_client.hpp
/// @copyright KMX Systems

#pragma once

#ifndef PCH
    #include <chrono>
    #include <string>
#endif

namespace kmx::lm::package_verifier
{

    /// @brief Injection-safe wrapper around the system @c curl binary.
    ///
    /// Every public method validates the supplied URL against a strict allow-list
    /// before constructing any shell command, preventing shell-injection attacks.
    /// The class is non-instantiable — all interface members are static.
    class http_client
    {
    public:
        http_client() = delete;

        /// @brief Default overall HTTP timeout used when callers pass 0.
        static constexpr std::chrono::seconds default_timeout {5};

        /// @brief Sets the process-wide default HTTP timeout.
        /// @param timeout New timeout value. Non-positive values are ignored.
        static void set_default_timeout(std::chrono::seconds timeout) noexcept;

        /// @brief Returns the current process-wide default HTTP timeout.
        [[nodiscard]] static std::chrono::seconds get_default_timeout() noexcept;

        /// @brief Fetches @p url and returns the response body.
        /// @param url         Resource to fetch.  Must be a valid http/https URL.
        /// @param timeout_sec Overall request timeout in seconds.
        ///        When set to 0 or a negative value, @ref get_default_timeout is used.
        /// @return Response body as a string, or an empty string on any error.
        [[nodiscard]] static std::string fetch(const std::string& url, int timeout_sec = static_cast<int>(default_timeout.count()));

        /// @brief Downloads @p url to @p dest_path using a conditional GET.
        ///
        /// The file is re-downloaded only when the server copy is newer than the
        /// local file (curl @c -z flag), making repeated calls inexpensive.
        /// @param url         Resource to download.
        /// @param dest_path   Destination file path on disk.
        /// @param timeout_sec Overall request timeout in seconds.
        ///        When set to 0 or a negative value, @ref get_default_timeout is used.
        /// @return @c true on success (including HTTP 304 Not Modified).
        static bool download_to_file(const std::string& url, const std::string& dest_path,
                                     int timeout_sec = static_cast<int>(default_timeout.count()));

    private:
        /// @brief Returns @c true iff @p url uses http/https and contains no shell metacharacters.
        [[nodiscard]] static bool is_safe_url(const std::string& url) noexcept;
    };

} // namespace kmx::lm::package_verifier
