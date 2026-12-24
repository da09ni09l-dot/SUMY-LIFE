#pragma once

#include <string_view>

namespace sumy {

class Application final {
public:
    explicit Application(std::string_view title);
    int run();

private:
    std::string_view title_;
};

} // namespace sumy
