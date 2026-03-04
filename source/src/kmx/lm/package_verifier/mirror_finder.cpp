//  Copyright (c) 2026 - present KMX Systems. All rights reserved.
/// @file src/kmx/lm/package_verifier/mirror_finder.cpp
/// @copyright KMX Systems

#include "kmx/lm/package_verifier/mirror_finder.hpp"
#include "kmx/lm/package_verifier/http_client.hpp"

#ifndef PCH
    #include <algorithm>
    #include <array>
    #include <cctype>
    #include <iostream>
    #include <regex>
    #include <sstream>
    #include <stdexcept>
    #include <string>
    #include <unordered_set>
    #include <vector>
#endif

namespace kmx::lm::package_verifier
{

    static void insert_unique_url(std::vector<std::string>& ordered, std::unordered_set<std::string>& seen, std::string url)
    {
        if (url.empty())
            return;
        if (url.back() != '/')
            url += '/';
        if (seen.insert(url).second)
            ordered.push_back(std::move(url));
    }

    static bool contains_keyword(const std::string& text, const char* keyword)
    {
        return text.find(keyword) != std::string::npos;
    }

    static bool is_noise_mint_url(const std::string& url)
    {
        static const std::array<const char*, 5> noise {"mirrors.php", "github.com", "forums.linuxmint.com", "blog.linuxmint.com",
                                                       "community.linuxmint.com"};

        return std::any_of(noise.cbegin(), noise.cend(), [&](const char* kw) { return contains_keyword(url, kw); });
    }

    mirror_finder::mirror_finder(std::string mint_codename): mint_codename_(std::move(mint_codename))
    {
        if (!is_valid_codename(mint_codename_))
            throw std::invalid_argument("Invalid Mint codename '" + mint_codename_ + "': must contain only lowercase letters.");
    }

    bool mirror_finder::is_valid_codename(const std::string& codename) noexcept
    {
        if (codename.empty())
            return false;
        return std::all_of(codename.cbegin(), codename.cend(),
                           [](unsigned char c) { return (std::isalpha(c) != 0) && (std::islower(c) != 0); });
    }

    std::string mirror_finder::parse_conf_field(const std::string& conf, const std::string& key)
    {
        const std::string prefix = key + '=';
        std::istringstream stream(conf);
        std::string line;
        while (std::getline(stream, line))
        {
            if (!line.starts_with(prefix))
                continue;
            std::string val = line.substr(prefix.size());
            // Trim leading whitespace.
            const auto start = val.find_first_not_of(" \t");
            if (start != std::string::npos)
                val = val.substr(start);
            // Trim trailing whitespace and carriage return.
            const auto end = val.find_last_not_of(" \t\r\n");
            if (end != std::string::npos)
                val.resize(end + 1);
            return val;
        }
        return {};
    }

    std::string mirror_finder::resolve_ubuntu_codename() const
    {
        // Fetch the official per-release mintsources.conf from GitHub;
        // contains `base_codename=<ubuntu-codename>` for every Mint release.
        const std::string url = "https://raw.githubusercontent.com/linuxmint/mintsources/"
                                "master/usr/share/mintsources/" +
                                mint_codename_ + "/mintsources.conf";

        const std::string conf = http_client::fetch(url);
        if (!conf.empty())
        {
            const std::string codename = parse_conf_field(conf, "base_codename");
            if (!codename.empty() && is_valid_codename(codename))
                return codename;
        }

        throw std::runtime_error("Could not resolve Ubuntu base codename for Mint release '" + mint_codename_ +
                                 "'.\nCheck the codename spelling and your internet connection.");
    }

    std::vector<std::string> mirror_finder::get_mint_mirrors(const std::string& custom_mirror) const
    {
        if (!custom_mirror.empty())
            return {custom_mirror};

        // vector+set pair preserves insertion order with O(1) duplicate detection.
        std::vector<std::string> ordered;
        std::unordered_set<std::string> seen;

        // Canonical Mint mirror is unconditionally first.
        insert_unique_url(ordered, seen, "http://packages.linuxmint.com/");

        // Scrape community mirrors from the official mirrors page.
        try
        {
            const std::string html = http_client::fetch("https://linuxmint.com/mirrors.php");
            if (html.empty())
                return ordered;

            static const std::regex mirror_re {R"((?:href=["']|>)(http[^"'><\s]+)(?:["'|<]))"};

            for (auto it = std::sregex_iterator(html.cbegin(), html.cend(), mirror_re); it != std::sregex_iterator {}; ++it)
            {
                std::string m = (*it)[1].str();
                const bool is_mint = (m.find("linuxmint") != std::string::npos);
                const bool is_noise = is_noise_mint_url(m);
                if (is_mint && !is_noise)
                    insert_unique_url(ordered, seen, std::move(m));
            }
        }
        catch (const std::exception& e)
        {
            std::cerr << "[mirror_finder] Warning: could not scrape Mint mirrors: " << e.what() << '\n';
        }

        return ordered;
    }

    std::vector<std::string> mirror_finder::get_ubuntu_mirrors(const std::string& ubuntu_codename, const std::string& custom_mirror) const
    {
        if (!custom_mirror.empty())
            return {custom_mirror};

        std::vector<std::string> ordered;
        std::unordered_set<std::string> seen;

        // Canonical Ubuntu archive for ubuntu_codename is always the first entry.
        // The codename itself is used by the downloader when constructing the
        // Packages.gz path (dists/<ubuntu_codename>/...) — not in the mirror base URL.
        (void) ubuntu_codename;
        insert_unique_url(ordered, seen, "http://archive.ubuntu.com/ubuntu/");

        // Discover per-country mirror lists from the mirrors.ubuntu.com index
        //
        // http://mirrors.ubuntu.com/ is an Apache directory listing whose entries
        // are two-letter country-code files (e.g. US.txt, GB.txt).  Fetching each
        // file yields the Ubuntu mirrors available in that country, giving a
        // richer, geographically-organised list compared to the single mirrors.txt
        // aggregate.
        try
        {
            static const std::string index_url = "http://mirrors.ubuntu.com/";
            const std::string index_html = http_client::fetch(index_url);
            if (index_html.empty())
                return ordered;

            // Match href values that look like country-code files: one or more
            // uppercase letters followed by .txt (e.g. "US.txt", "GB.txt").
            // Named delimiter "re" avoids collision with )" inside the pattern.
            static const std::regex country_file_re {R"re(href="([A-Z]+\.txt)")re"};

            std::vector<std::string> txt_urls;
            for (auto it = std::sregex_iterator(index_html.cbegin(), index_html.cend(), country_file_re); it != std::sregex_iterator {};
                 ++it)
                txt_urls.push_back(index_url + (*it)[1].str());

            std::string line;
            line.reserve(256u);

            // Fetch each country file and collect mirror base URLs.
            for (const auto& txt_url: txt_urls)
            {
                const auto txt = http_client::fetch(txt_url);
                if (txt.empty())
                    continue;

                std::istringstream ss(txt);
                while (std::getline(ss, line))
                {
                    if (!line.empty() && line.back() == '\r')
                        line.pop_back();
                    if (line.starts_with("http"))
                        insert_unique_url(ordered, seen, std::move(line));
                }
            }
        }
        catch (const std::exception& e)
        {
            std::cerr << "[mirror_finder] Warning: could not fetch Ubuntu mirrors: " << e.what() << '\n';
        }

        return ordered;
    }

} // namespace kmx::lm::package_verifier
