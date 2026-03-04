//  Copyright (c) 2026 - present KMX Systems. All rights reserved.
/// @file src/main.cpp
/// @copyright KMX Systems

#include "kmx/lm/package_verifier/application.hpp"

int main(int argc, char** argv)
{
    kmx::lm::package_verifier::application app;
    return app.run(argc, argv);
}
