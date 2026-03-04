//  Copyright (c) 2026 - present KMX Systems. All rights reserved.
/// @file src/kmx/lm/package_verifier/package_downloader.cpp
/// @copyright KMX Systems

#include "kmx/lm/package_verifier/package_downloader.hpp"
#include "kmx/lm/package_verifier/http_client.hpp"
#include "kmx/lm/package_verifier/package_parser.hpp"

#ifndef PCH
    #include <atomic>
    #include <filesystem>
    #include <string>
    #include <thread>
    #include <utility>
    #include <vector>
#endif

namespace kmx::lm::package_verifier
{

    static std::string build_packages_url(const std::string& mirror, const std::string& codename, const std::string& component,
                                          const std::string& architecture)
    {
        std::string base = mirror;
        if (!base.empty() && base.back() != '/')
            base += '/';

        return base + "dists/" + codename + "/" + component + "/binary-" + architecture + "/Packages.gz";
    }

    static void fetch_worker_loop(const std::vector<std::string>& mirrors, const std::string& codename, const std::string& component,
                                  const std::string& architecture, progress_callback_t on_progress, std::atomic<std::size_t>& next_index,
                                  mirror_results_t& results)
    {
        while (true)
        {
            const std::size_t i = next_index.fetch_add(1);
            if (i >= mirrors.size())
                break;

            const std::string pkg_url = build_packages_url(mirrors[i], codename, component, architecture);
            package_map_t pkgs = package_downloader::fetch(pkg_url);
            if (on_progress)
                on_progress(pkg_url, pkgs.size());

            results[i] = {mirrors[i], std::move(pkgs)};
        }
    }

    package_downloader::package_downloader(unsigned int max_concurrent): max_concurrent_(max_concurrent)
    {
    }

    std::string package_downloader::cache_path_for(const std::string& url)
    {
        static constexpr const char cache_dir[] = "/tmp/mint_verifier_cache/";
        std::filesystem::create_directories(cache_dir);
        return std::string(cache_dir) + std::to_string(std::hash<std::string> {}(url)) + "_Packages.gz";
    }

    package_map_t package_downloader::fetch(const std::string& repo_url)
    {
        const std::string cache = cache_path_for(repo_url);
        // Conditional GET: re-download only when the server copy is newer.
        http_client::download_to_file(repo_url, cache);
        return package_parser::parse_gzip_file(cache);
    }

    mirror_results_t package_downloader::fetch_all(const std::vector<std::string>& mirrors, const std::string& codename,
                                                   const std::string& component, const std::string& architecture,
                                                   progress_callback_t on_progress) const
    {
        mirror_results_t results(mirrors.size());
        if (mirrors.empty())
            return results;

        const std::size_t worker_count = std::min(static_cast<std::size_t>(std::max(1u, max_concurrent_)), mirrors.size());

        std::atomic<std::size_t> next_index {0};
        std::vector<std::thread> workers;
        workers.reserve(worker_count);

        for (std::size_t i = 0; i < worker_count; ++i)
            workers.emplace_back(fetch_worker_loop, std::cref(mirrors), std::cref(codename), std::cref(component), std::cref(architecture),
                                 on_progress, std::ref(next_index), std::ref(results));

        for (auto& t: workers)
            t.join();

        return results;
    }

} // namespace kmx::lm::package_verifier
