#include "KnownCode.h"
#include "Sha256.h"
#include "UserPaths.h"

#include <fstream>
#include <iostream>
#include <utility>

namespace bbfx {

namespace {
std::string print(const std::string& source) { return Sha256::hashBuffer(source.data(), source.size()); }
std::filesystem::path keptFile() { return UserPaths::settingsDir() / "known_code.txt"; }
} // namespace

KnownCode& KnownCode::instance() {
    static KnownCode one;
    return one;
}

void KnownCode::read() {
    if (std::exchange(mRead, true)) return;
    std::ifstream file(keptFile());
    for (std::string line; std::getline(file, line);)
        if (line.size() == 64) mPrints.insert(line);
}

bool KnownCode::knows(const std::string& source) {
    read();
    return mPrints.count(print(source)) > 0;
}

void KnownCode::learn(const std::string& source) {
    read();
    auto one = print(source);
    if (mPrints.insert(one).second) mNew.push_back(std::move(one));
}

void KnownCode::keep() {
    if (mNew.empty()) return;
    // Ajoutées à la suite : un autre Studio ouvert garde les siennes.
    std::ofstream file(keptFile(), std::ios::app);
    for (const auto& one : mNew) file << one << '\n';
    file.flush();
    if (file) mNew.clear();
    else std::cerr << "[KnownCode] " << keptFile() << " cannot be written" << std::endl;
}

} // namespace bbfx
