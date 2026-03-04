//  Copyright (c) 2026 - present KMX Systems. All rights reserved.
/// @file src/kmx/lm/package_verifier/package_parser.cpp
/// @copyright KMX Systems

#include "kmx/lm/package_verifier/package_parser.hpp"

#ifndef PCH
    #include <array>
    #include <cctype>
    #include <sstream>
    #include <string>
    #include <string_view>
    #include <zlib.h>
#endif

namespace kmx::lm::package_verifier
{

    static bool parse_sha256_hex(std::string_view text, std::array<char, 64u>& out) noexcept
    {
        if (text.size() != out.size())
            return false;

        for (std::size_t i = 0; i < out.size(); ++i)
        {
            const unsigned char c = static_cast<unsigned char>(text[i]);
            if (std::isxdigit(c) == 0)
                return false;
            out[i] = static_cast<char>(std::tolower(c));
        }
        return true;
    }

    static void commit_package(package_map_t& packages, std::string& current_package, std::string& current_version,
                               std::string& current_sha256)
    {
        if (!current_package.empty() && !current_version.empty() && !current_sha256.empty())
        {
            std::array<char, 64u> sha256 {};
            if (parse_sha256_hex(current_sha256, sha256))
            {
                const std::string key = current_package + "::" + current_version;
                packages.emplace(key, package_info {sha256});
            }
        }

        current_package.clear();
        current_version.clear();
        current_sha256.clear();
    }

    package_map_t package_parser::parse(std::istream& stream)
    {
        package_map_t packages;

        std::string current_package;
        std::string current_version;
        std::string current_sha256;

        std::string line;
        while (std::getline(stream, line))
        {
            // Strip trailing carriage return (CRLF files from some mirrors).
            if (!line.empty() && line.back() == '\r')
                line.pop_back();

            if (line.empty())
            {
                // A blank line terminates the current stanza.
                commit_package(packages, current_package, current_version, current_sha256);
                continue;
            }

            // Fast prefix checks — avoids redundant std::string construction.
            if (line.starts_with("Package: "))
                current_package = line.substr(9);
            else if (line.starts_with("Version: "))
                current_version = line.substr(9);
            else if (line.starts_with("SHA256: "))
                current_sha256 = line.substr(8);
        }

        // Handle a final stanza not followed by a blank line.
        commit_package(packages, current_package, current_version, current_sha256);

        return packages;
    }

    package_map_t package_parser::parse(const std::string& content)
    {
        std::istringstream stream(content);
        return parse(stream);
    }

    package_map_t package_parser::parse_gzip_file(const std::string& gz_path)
    {
        package_map_t packages;

        gzFile gz = gzopen(gz_path.c_str(), "rb");
        if (!gz)
            return packages;

        std::string current_package;
        std::string current_version;
        std::string current_sha256;
        std::array<char, 65536> buffer {};

        while (gzgets(gz, buffer.data(), static_cast<int>(buffer.size())) != nullptr)
        {
            std::string line(buffer.data());

            // Strip trailing newline and carriage return.
            while (!line.empty() && (line.back() == '\n' || line.back() == '\r'))
                line.pop_back();

            if (line.empty())
            {
                commit_package(packages, current_package, current_version, current_sha256);
                continue;
            }

            if (line.starts_with("Package: "))
                current_package = line.substr(9);
            else if (line.starts_with("Version: "))
                current_version = line.substr(9);
            else if (line.starts_with("SHA256: "))
                current_sha256 = line.substr(8);
        }

        commit_package(packages, current_package, current_version, current_sha256);
        gzclose(gz);
        return packages;
    }

} // namespace kmx::lm::package_verifier
