#include "features/comfort/screen_particles.hpp"

#include <cctype>
#include <cstddef>

namespace evr::comfort {

namespace {

bool isSpace(char c) {
    return std::isspace(static_cast<unsigned char>(c)) != 0;
}

std::string_view trimmed(std::string_view text) {
    while (!text.empty() && isSpace(text.front())) {
        text.remove_prefix(1);
    }
    while (!text.empty() && isSpace(text.back())) {
        text.remove_suffix(1);
    }
    return text;
}

// `text` equals `name` (lower case), any case.
bool namedNoCase(std::string_view text, std::string_view name) {
    if (text.size() != name.size()) {
        return false;
    }
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(text[i])) != name[i]) {
            return false;
        }
    }
    return true;
}

} // namespace

std::optional<ScreenParticles> parseScreenParticles(std::string_view text) {
    const std::string_view t = trimmed(text);
    for (const ScreenParticles mode : {ScreenParticles::Hidden, ScreenParticles::Game}) {
        if (namedNoCase(t, screenParticlesName(mode))) {
            return mode;
        }
    }
    return std::nullopt;
}

const char* screenParticlesName(ScreenParticles mode) {
    return mode == ScreenParticles::Game ? "game" : "hidden";
}

ScreenParticles screenParticlesFrom(std::optional<std::string_view> text, bool& known) {
    known = true;
    if (!text || trimmed(*text).empty()) {
        return ScreenParticles::Hidden;
    }
    const std::optional<ScreenParticles> mode = parseScreenParticles(*text);
    known = mode.has_value();
    return mode.value_or(ScreenParticles::Hidden);
}

bool hideScreenParticle(ScreenParticles mode, bool guardAllows) {
    return mode == ScreenParticles::Hidden && guardAllows;
}

} // namespace evr::comfort
