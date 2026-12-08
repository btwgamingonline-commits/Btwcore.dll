#pragma once
#include "common.hpp"
#include <unordered_map>

namespace app {
// Paths are canonical logical names, not physical Windows filenames. Building
// once makes enumeration depend on this directory's children rather than on
// the size of the entire resource container.
class DirectoryIndex {
    std::unordered_map<std::string, std::set<std::string>> children_;
  public:
    void file(const std::string &name) {
        if (name.empty()) return;
        std::string parent;
        size_t begin = 0;
        for (;;) {
            auto slash = name.find('/', begin);
            auto part = name.substr(begin, slash == std::string::npos ? slash : slash - begin);
            children_[parent].insert(part);
            if (slash == std::string::npos) break;
            parent = parent.empty() ? part : parent + "/" + part;
            begin = slash + 1;
        }
    }
    void directory(const std::string &name) {
        file(name);
        children_.try_emplace(name);
    }
    bool containsDirectory(const std::string &name) const {
        return children_.find(name) != children_.end();
    }
    const std::set<std::string> &children(const std::string &name) const {
        static const std::set<std::string> empty;
        auto found = children_.find(name);
        return found == children_.end() ? empty : found->second;
    }
};
}
