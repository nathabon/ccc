#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <sys/wait.h>
#include <vector>

#include "doctest/doctest.h"

namespace fs = std::filesystem;

struct RunResult {
    bool exited;
    int code;
};

RunResult run(const std::string& command) {
    int status = std::system(command.c_str());
    if (WIFEXITED(status)) return { true, WEXITSTATUS(status) };
    return { false, -1 };
}


// Sorted
std::vector<fs::path> cFilesIn(const fs::path& dir) {
    std::vector<fs::path> files;
    for (const auto& entry : fs::directory_iterator(dir))
        if (entry.path().extension() == ".c") files.push_back(entry.path());
    std::sort(files.begin(), files.end());
    return files;
}

// "return_25__25.c" -> 25 (the number after the last "__")
int expectedCode(const std::string& stem) {
    return std::stoi(stem.substr(stem.rfind("__") + 2));
}

TEST_CASE("valid programs compile and return the expected code") {
    for (const fs::path& file : cFilesIn("test/valid")) {
        const std::string name = file.stem().string();
        SUBCASE(name.c_str()) {
            const fs::path exe = fs::temp_directory_path() / ("ccc_test_" + name);

            RunResult build = run("./ccc " + file.string() + " -o " + exe.string() + " --no-print");
            CHECK(build.exited);
            CHECK(build.code == 0);

            // Only execute if compilation succeeded.
            if (build.exited && build.code == 0) {
                RunResult result = run(exe);

                CHECK(result.exited);
                CHECK(result.code == expectedCode(name));
            }

            fs::remove(exe);
        }
    }
}

TEST_CASE("invalid programs are rejected") {
    for (const fs::path& file : cFilesIn("test/invalid")) {
        const std::string name = file.stem().string();
        SUBCASE(name.c_str()) {
            const fs::path out = fs::temp_directory_path() / ("ccc_test_" + name + ".s");

            RunResult r = run("./ccc " + file.string() + " -S -o " + out.string() + "  --no-print");
            CHECK(r.exited);
            CHECK(r.code != 0);
            CHECK_FALSE(fs::exists(out));

            fs::remove(out);
        }
    }
}
