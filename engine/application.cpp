#include "engine/application.hpp"

#include <iostream>

namespace sumy {

Application::Application(const std::string_view title)
    : title_(title) {}

int Application::run() {
    std::cout << "====================================\n";
    std::cout << "  " << title_ << "\n";
    std::cout << "  SUMY-LIFE engine bootstrap v0.1.0\n";
    std::cout << "====================================\n";
    std::cout << "Engine status: initialized\n";
    std::cout << "World status: configuration stage\n";
    std::cout << "Next milestone: window and renderer\n";
    return 0;
}

} // namespace sumy
