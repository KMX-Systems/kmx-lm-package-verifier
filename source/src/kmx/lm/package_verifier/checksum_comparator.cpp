//  Copyright (c) 2026 - present KMX Systems. All rights reserved.
/// @file src/kmx/lm/package_verifier/checksum_comparator.cpp
/// @copyright KMX Systems

#include "kmx/lm/package_verifier/checksum_comparator.hpp"

#ifndef PCH
    #include <algorithm>
    #include <array>
    #include <fstream>
    #include <iostream>
    #include <map>
    #include <string>
    #include <unordered_map>
#endif

namespace kmx::lm::package_verifier
{

    static std::pair<std::string, std::string> split_package_key(const std::string& key)
    {
        const std::size_t sep = key.find("::");
        if (sep == std::string::npos)
            return {key, {}};
        return {key.substr(0, sep), key.substr(sep + 2)};
    }

    static std::string sha256_to_string(const std::array<char, 64u>& sha256)
    {
        return std::string(sha256.cbegin(), sha256.cend());
    }

    void checksum_comparator::generate_reports(const std::string& os_name, const mirror_results_t& mirror_results) const
    {
        // 1. CSV inventory

        const std::string csv_path = os_name + "_packages.csv";
        std::ofstream csv(csv_path);
        csv << "Package,Version,SHA256,Mirror\n";

        // Build: pkg_key -> mirror_url -> sha256.
        // std::map keeps mirror URLs in stable lexicographic order.
        std::unordered_map<std::string, std::map<std::string, std::array<char, 64u>>> by_pkg;

        for (const auto& [mirror_url, packages]: mirror_results)
            for (const auto& [pkg_key, info]: packages)
            {
                const auto [name, version] = split_package_key(pkg_key);
                csv << name << ',' << version << ',';
                csv.write(info.sha256.data(), static_cast<std::streamsize>(info.sha256.size()));
                csv << ',' << mirror_url << '\n';
                by_pkg[pkg_key][mirror_url] = info.sha256;
            }

        csv.close();
        std::cout << "Generated CSV: " << csv_path << '\n';

        // 2. Mismatch report

        const std::string diff_path = os_name + "_mismatches.txt";
        std::ofstream diff(diff_path);

        bool found = false;
        for (const auto& [pkg_key, mirror_sums]: by_pkg)
        {
            // At least two mirrors required for a meaningful comparison.
            if (mirror_sums.size() < 2)
                continue;

            const std::array<char, 64u>& first = mirror_sums.begin()->second;
            const bool mismatch = std::any_of(mirror_sums.cbegin(), mirror_sums.cend(), [&](const auto& kv) { return kv.second != first; });

            if (!mismatch)
                continue;

            found = true;
            diff << "MISMATCH  " << pkg_key << '\n';
            for (const auto& [mirror_url, sha]: mirror_sums)
                diff << "  " << sha256_to_string(sha) << "  " << mirror_url << '\n';
            diff << '\n';
        }

        if (!found)
            diff << "No mismatches detected. All packages match across all mirrors.\n";

        diff.close();
        std::cout << "Generated mismatch report: " << diff_path << '\n';
    }

} // namespace kmx::lm::package_verifier
