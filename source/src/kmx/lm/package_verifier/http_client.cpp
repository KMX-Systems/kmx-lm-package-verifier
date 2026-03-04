//  Copyright (c) 2026 - present KMX Systems. All rights reserved.
/// @file src/kmx/lm/package_verifier/http_client.cpp
/// @copyright KMX Systems

#include "kmx/lm/package_verifier/http_client.hpp"

#ifndef PCH
    #include <array>
    #include <atomic>
    #include <chrono>
    #include <cstdio>
    #include <cstdlib>
    #include <iostream>
    #include <memory>
    #include <regex>
    #include <string>
    #include <sys/wait.h>
#endif

namespace kmx::lm::package_verifier
{

    static std::atomic<int> g_default_timeout_sec {static_cast<int>(http_client::default_timeout.count())};

    struct pipe_deleter
    {
        void operator()(FILE* fp) const noexcept
        {
            if (fp)
                pclose(fp);
        }
    };

    static int resolve_timeout_sec(int requested_timeout_sec)
    {
        if (requested_timeout_sec > 0)
            return requested_timeout_sec;

        const int configured = g_default_timeout_sec.load();
        return (configured > 0) ? configured : static_cast<int>(http_client::default_timeout.count());
    }

    static int decode_exit_code(int status)
    {
        if (status == -1)
            return -1;
        if (WIFEXITED(status))
            return WEXITSTATUS(status);
        return -1;
    }

    void http_client::set_default_timeout(std::chrono::seconds timeout) noexcept
    {
        const auto sec = timeout.count();
        if (sec > 0)
            g_default_timeout_sec.store(static_cast<int>(sec));
    }

    std::chrono::seconds http_client::get_default_timeout() noexcept
    {
        const int sec = g_default_timeout_sec.load();
        return std::chrono::seconds {(sec > 0) ? sec : static_cast<int>(default_timeout.count())};
    }

    bool http_client::is_safe_url(const std::string& url) noexcept
    {
        // RFC-3986 unreserved + sub-delimiters + pct-encoded; excludes
        // single-quotes and whitespace so the URL is safe in a single-quoted
        // shell argument.
        static const std::regex safe_url_re {R"(^https?://[A-Za-z0-9\-._~:/?#\[\]@!$&()*+,;=%]+$)"};
        return std::regex_match(url, safe_url_re);
    }

    std::string http_client::fetch(const std::string& url, int timeout_sec)
    {
        if (!is_safe_url(url))
            return {};

        const int effective_timeout_sec = resolve_timeout_sec(timeout_sec);

        const std::string cmd = "curl -sL --connect-timeout " + std::to_string(effective_timeout_sec) + " --max-time " +
                                std::to_string(effective_timeout_sec) + " -- '" + url + "' 2>/dev/null";

        std::unique_ptr<FILE, pipe_deleter> pipe(popen(cmd.c_str(), "r"));
        if (!pipe)
            return {};

        std::array<char, 8192> buf {};
        std::string result;
        while (fgets(buf.data(), static_cast<int>(buf.size()), pipe.get()))
            result += buf.data();

        const int curl_status = pclose(pipe.release());
        const int exit_code = decode_exit_code(curl_status);
        if (exit_code == 28)
        {
            std::cerr << "[http_client] Timeout after " << effective_timeout_sec << "s: " << url << '\n';
            return {};
        }

        if (exit_code != 0)
        {
            std::cerr << "[http_client] Request failed (curl exit " << exit_code << "): " << url << '\n';
            return {};
        }

        return result;
    }

    bool http_client::download_to_file(const std::string& url, const std::string& dest_path, int timeout_sec)
    {
        if (!is_safe_url(url))
            return false;

        const int effective_timeout_sec = resolve_timeout_sec(timeout_sec);

        const std::string cmd = "curl -sLf --connect-timeout " + std::to_string(effective_timeout_sec) + " --max-time " +
                                std::to_string(effective_timeout_sec) + " -z '" + dest_path + "' -o '" + dest_path + "' -- '" + url +
                                "' >/dev/null 2>&1";

        const int status = std::system(cmd.c_str()); // NOLINT(concurrency-mt-unsafe)
        const int exit_code = decode_exit_code(status);

        if (exit_code == 28)
        {
            std::cerr << "[http_client] Timeout after " << effective_timeout_sec << "s: " << url << '\n';
            return false;
        }

        if (exit_code != 0)
        {
            std::cerr << "[http_client] Download failed (curl exit " << exit_code << "): " << url << '\n';
            return false;
        }

        return true;
    }

} // namespace kmx::lm::package_verifier
