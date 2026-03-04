//  Copyright (c) 2026 - present KMX Systems. All rights reserved.
/// @file include/kmx/lm/package_verifier/package_parser.hpp
/// @copyright KMX Systems

#pragma once

#include "kmx/lm/package_verifier/types.hpp"

#ifndef PCH
    #include <istream>
    #include <string>
#endif

namespace kmx::lm::package_verifier
{

    /// @brief Stateless parser for Debian binary package index files.
    ///
    /// Parses the @c Packages format as defined in the Debian Policy Manual §5.1.
    /// Stanzas are terminated by a blank line; fields follow @c "Key: Value" syntax.
    /// Only the @c Package:, @c Version:, and @c SHA256: fields are extracted;
    /// all other fields are silently ignored.  Stanzas missing any of the three
    /// required fields are silently skipped.
    class package_parser
    {
    public:
        package_parser() = delete;

        /// @brief Parses all package stanzas from @p stream.
        /// @param stream  Input stream containing an uncompressed Packages index.
        /// @return A @ref package_map_t populated from every complete stanza.
        [[nodiscard]] static package_map_t parse(std::istream& stream);

        /// @brief Convenience overload that wraps @p content in a @c std::istringstream.
        /// @param content  Full text of an uncompressed Packages index.
        /// @return A @ref package_map_t populated from every complete stanza.
        [[nodiscard]] static package_map_t parse(const std::string& content);

        /// @brief Parses a gzip-compressed Packages index directly from disk.
        /// @param gz_path  Path to a @c Packages.gz file.
        /// @return A @ref package_map_t populated from every complete stanza.
        [[nodiscard]] static package_map_t parse_gzip_file(const std::string& gz_path);
    };

} // namespace kmx::lm::package_verifier
