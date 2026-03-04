//  Copyright (c) 2026 - present KMX Systems. All rights reserved.
/// @file src/kmx/lm/package_verifier/application.cpp
/// @copyright KMX Systems

#include "kmx/lm/package_verifier/application.hpp"

#include "kmx/lm/package_verifier/checksum_comparator.hpp"
#include "kmx/lm/package_verifier/http_client.hpp"
#include "kmx/lm/package_verifier/package_downloader.hpp"

#ifndef PCH
    #include <fstream>
    #include <iomanip>
    #include <iostream>
    #include <mutex>
    #include <sstream>
    #include <stdexcept>
    #include <utility>
#endif

namespace kmx::lm::package_verifier
{

    static void update_progress_line(int& completed, std::mutex& io_mtx, const int total_tasks, const std::string& url,
                                     const std::size_t package_count)
    {
        std::lock_guard lock(io_mtx);
        const int done = ++completed;
        const std::string disp = (url.size() > 55) ? (url.substr(0, 52) + "...") : url;
        std::cout << "\r[" << done << '/' << total_tasks << "] " << package_count << " pkgs  " << disp << "          \r";
        if ((done % 32) == 0)
            std::cout << std::flush;
        if (done == total_tasks)
            std::cout << '\n' << std::flush;
    }

    int application::run(const int argc, char** argv) const noexcept
    {
        if (argc < 2 || argc > 3)
        {
            print_usage(argv[0]);
            return 1;
        }

        try
        {
            if (argc == 3)
                configure_timeout(argv[2]);

            execute(argv[1]);
            return 0;
        }
        catch (const std::exception& e)
        {
            std::cerr << "Error: " << e.what() << '\n';
            return 1;
        }
        catch (...)
        {
            std::cerr << "Error: Unknown failure.\n";
            return 1;
        }
    }

    void application::print_usage(const char* prog)
    {
        std::cerr << "Usage: " << prog << " <linux_mint_codename> [timeout_sec]\n"
                  << "Example: " << prog << " zena 5\n";
    }

    void application::configure_timeout(const std::string& timeout_arg)
    {
        std::size_t processed = 0;
        const int timeout_sec = std::stoi(timeout_arg, &processed);
        if (processed != timeout_arg.size() || timeout_sec <= 0)
            throw std::invalid_argument("timeout_sec must be a positive integer.");

        http_client::set_default_timeout(std::chrono::seconds {timeout_sec});
    }

    std::size_t application::read_peak_rss_kb()
    {
        std::ifstream status("/proc/self/status");
        std::string line;
        while (std::getline(status, line))
        {
            if (!line.starts_with("VmHWM:"))
                continue;

            std::istringstream iss(line.substr(6));
            std::size_t kb = 0;
            iss >> kb;
            return kb;
        }
        return 0;
    }

    double application::kb_to_gb(const std::size_t kb) noexcept
    {
        return static_cast<double>(kb) / (1024.0 * 1024.0);
    }

    void application::print_peak_rss(const char* label)
    {
        const std::size_t kb = read_peak_rss_kb();
        std::cout << "[telemetry] " << label << " peak RSS: " << std::fixed << std::setprecision(2) << kb_to_gb(kb) << " GiB\n";
    }

    double application::seconds_between(const time_point_t from, const time_point_t to) noexcept
    {
        return std::chrono::duration<double>(to - from).count();
    }

    void application::print_runtime_summary(const time_point_t run_start, const time_point_t resolve_done,
                                            const time_point_t discovery_done, const time_point_t download_done,
                                            const time_point_t report_done)
    {
        std::cout << "\n=== Runtime telemetry ===\n"
                  << "Resolve base codename: " << seconds_between(run_start, resolve_done) << " s\n"
                  << "Mirror discovery:      " << seconds_between(resolve_done, discovery_done) << " s\n"
                  << "Downloads:             " << seconds_between(discovery_done, download_done) << " s\n"
                  << "Report generation:     " << seconds_between(download_done, report_done) << " s\n"
                  << "Total:                 " << seconds_between(run_start, report_done) << " s\n";
    }

    application::target_info application::resolve_target(const std::string& mint_codename)
    {
        target_info target {mirror_finder(mint_codename), {}};
        target.ubuntu_codename = target.finder.resolve_ubuntu_codename();
        return target;
    }

    application::mirror_lists application::discover_mirrors(const target_info& target)
    {
        std::cout << "Fetching mirror lists...\n";
        mirror_lists mirrors {target.finder.get_mint_mirrors(), target.finder.get_ubuntu_mirrors(target.ubuntu_codename)};
        std::cout << "Found " << mirrors.mint.size() << " Mint mirrors and " << mirrors.ubuntu.size() << " Ubuntu mirrors.\n";
        print_peak_rss("after mirror discovery");
        return mirrors;
    }

    application::download_results application::download_packages(const target_info& target, const mirror_lists& mirrors)
    {
        const component_list_t mint_components {"main", "upstream", "import", "backport"};
        const component_list_t ubuntu_components {"main", "restricted", "universe", "multiverse"};

        const int total_tasks =
            static_cast<int>((mirrors.mint.size() * mint_components.size()) + (mirrors.ubuntu.size() * ubuntu_components.size()));
        int completed = 0;
        std::mutex io_mtx;

        const auto progress = [&](const std::string& url, const std::size_t n)
        { update_progress_line(completed, io_mtx, total_tasks, url, n); };

        const package_downloader downloader;
        mirror_results_t mint_results;
        mirror_results_t ubuntu_results;

        mint_results.reserve(mirrors.mint.size() * mint_components.size());
        ubuntu_results.reserve(mirrors.ubuntu.size() * ubuntu_components.size());

        const auto start = clock_t::now();

        for (const auto& comp: mint_components)
        {
            auto part = downloader.fetch_all(mirrors.mint, target.finder.mint_codename(), comp, "amd64", progress);
            for (auto& r: part)
                if (!r.second.empty())
                    mint_results.push_back(std::move(r));
        }

        for (const auto& comp: ubuntu_components)
        {
            auto part = downloader.fetch_all(mirrors.ubuntu, target.ubuntu_codename, comp, "amd64", progress);
            for (auto& r: part)
                if (!r.second.empty())
                    ubuntu_results.push_back(std::move(r));
        }

        const auto end = clock_t::now();
        std::cout << "\nAll downloads completed in " << seconds_between(start, end) << "s\n";
        print_peak_rss("after downloads");

        return download_results {std::move(mint_results), std::move(ubuntu_results), end};
    }

    application::time_point_t application::generate_reports(const download_results& results)
    {
        const checksum_comparator comparator;
        std::cout << "Generating Mint report...\n";
        comparator.generate_reports("linux_mint", results.mint);
        std::cout << "Generating Ubuntu report...\n";
        comparator.generate_reports("ubuntu", results.ubuntu);
        return clock_t::now();
    }

    void application::execute(const std::string& mint_codename) const
    {
        const auto run_start = clock_t::now();
        const int timeout_sec = static_cast<int>(http_client::get_default_timeout().count());
        std::cout << "HTTP timeout: " << timeout_sec << "s\n";

        const target_info target = resolve_target(mint_codename);
        std::cout << "Target: Linux Mint '" << target.finder.mint_codename() << "' (Ubuntu base: '" << target.ubuntu_codename << "')\n";
        const auto resolve_done = clock_t::now();

        const mirror_lists mirrors = discover_mirrors(target);
        const auto discovery_done = clock_t::now();

        const download_results results = download_packages(target, mirrors);
        const time_point_t report_done = generate_reports(results);

        print_runtime_summary(run_start, resolve_done, discovery_done, results.end_time, report_done);
        print_peak_rss("final");
    }

} // namespace kmx::lm::package_verifier
