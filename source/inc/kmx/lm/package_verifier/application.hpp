//  Copyright (c) 2025 - present KMX Systems. All rights reserved.
/// @file include/kmx/lm/package_verifier/application.hpp
/// @copyright KMX Systems

#pragma once

#include "kmx/lm/package_verifier/mirror_finder.hpp"
#include "kmx/lm/package_verifier/types.hpp"

#ifndef PCH
    #include <chrono>
    #include <string>
    #include <vector>
#endif

namespace kmx::lm::package_verifier
{

    class application final
    {
    public:
        int run(int argc, char** argv) const noexcept;

    private:
        using clock_t = std::chrono::steady_clock;
        using time_point_t = clock_t::time_point;
        using component_list_t = std::vector<std::string>;

        struct target_info
        {
            mirror_finder finder;
            std::string ubuntu_codename;
        };

        struct mirror_lists
        {
            std::vector<std::string> mint;
            std::vector<std::string> ubuntu;
        };

        struct download_results
        {
            mirror_results_t mint;
            mirror_results_t ubuntu;
            time_point_t end_time;
        };

        static void print_usage(const char* prog);
        static void configure_timeout(const std::string& timeout_arg);

        static std::size_t read_peak_rss_kb();
        static double kb_to_gb(std::size_t kb) noexcept;
        static void print_peak_rss(const char* label);

        static double seconds_between(time_point_t from, time_point_t to) noexcept;
        static void print_runtime_summary(time_point_t run_start, time_point_t resolve_done, time_point_t discovery_done,
                                          time_point_t download_done, time_point_t report_done);

        static target_info resolve_target(const std::string& mint_codename);
        static mirror_lists discover_mirrors(const target_info& target);
        static download_results download_packages(const target_info& target, const mirror_lists& mirrors);
        static time_point_t generate_reports(const download_results& results);

        void execute(const std::string& mint_codename) const;
    };

} // namespace kmx::lm::package_verifier
