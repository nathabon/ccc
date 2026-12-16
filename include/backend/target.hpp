#ifndef __BACKEND_TARGET__

#define __BACKEND_TARGET__

#include <iostream>
#include <string>

namespace backend {

enum class Architecture {
    ARM64,
    X86_64
};

enum class OperatingSystem {
    Linux,
    MacOS,
    Windows
};

struct Target {
    Architecture arch;
    OperatingSystem os;

    inline std::string to_string() {
        std::string _arch = arch == Architecture::ARM64 ? "arm64" : "x86_64";
        std::string _os;

        switch (os)
        {
        case OperatingSystem::MacOS:   _os = "macos"; break;
        case OperatingSystem::Linux:   _os = "linux"; break;
        case OperatingSystem::Windows: _os = "windows"; break;
        }

        return _arch + "-" + _os;
    }
};


constexpr Target detectHostTarget() {
#if defined(__aarch64__) || defined(_M_ARM64)
    constexpr Architecture arch = Architecture::ARM64;
#elif defined(__x86_64__) || defined(_M_X64)
    constexpr Architecture arch = Architecture::X86_64;
#else
    #error "Unsupported architecture"
#endif

#if defined(__linux__)
    constexpr OperatingSystem os = OperatingSystem::Linux;
#elif defined(__APPLE__)
    constexpr OperatingSystem os = OperatingSystem::MacOS;
#elif defined(_WIN32)
#error "Unsupported operating system"
    constexpr OperatingSystem os = OperatingSystem::Windows;
#else
    #error "Unsupported operating system"
#endif

    return {arch, os};
}

static constexpr Target DEFAULT_TARGET = detectHostTarget();


inline Target parseTarget(std::string target) {
    Target t = DEFAULT_TARGET;

    std::vector<std::string> tokens;
    std::stringstream ss(target);
    std::string token;

    while (std::getline(ss, token, '-')) {
        tokens.push_back(token);
    }

    // first : arch
    if (tokens[0] == "arm64") t.arch = Architecture::ARM64;
    else if (tokens[0] == "x86_64") t.arch = Architecture::X86_64;
    else throw std::runtime_error("Undefined architecture " + tokens[0]);

    // second : os
    if (tokens[1] == "linux") t.os = OperatingSystem::Linux;
    else if (tokens[1] == "macos") t.os = OperatingSystem::MacOS;
    else if (tokens[1] == "windows") t.os = OperatingSystem::Windows;
    else throw std::runtime_error("Undefined operating system " + tokens[1]);

    std::cout << t.to_string() << std::endl;

    return t;
}


}


#endif