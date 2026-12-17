#include "FileSystem.h"

#include <algorithm>
#include <sstream>

namespace minios {

FileSystem::FileSystem()
    : root_(std::make_unique<Node>(Node{"", true, "", nullptr, {}})),
      current_(root_.get()) {}

std::vector<std::string> FileSystem::components(const std::string& path) {
    std::vector<std::string> result;
    std::string part;
    for (const char c : path) {
        if (c == '/' || c == '\\') {
            if (!part.empty()) {
                result.push_back(part);
                part.clear();
            }
        } else {
            part += c;
        }
    }
    if (!part.empty()) result.push_back(part);
    return result;
}

FileSystem::Node* FileSystem::child(Node* node, const std::string& name) {
    const auto it = std::find_if(node->children.begin(), node->children.end(),
                                 [&name](const std::unique_ptr<Node>& entry) {
                                     return entry->name == name;
                                 });
    return it == node->children.end() ? nullptr : it->get();
}

const FileSystem::Node* FileSystem::child(const Node* node, const std::string& name) {
    const auto it = std::find_if(node->children.begin(), node->children.end(),
                                 [&name](const std::unique_ptr<Node>& entry) {
                                     return entry->name == name;
                                 });
    return it == node->children.end() ? nullptr : it->get();
}

FileSystem::Node* FileSystem::resolve(const std::string& path) {
    if (path.empty()) return current_;
    Node* node = (path.front() == '/' || path.front() == '\\') ? root_.get() : current_;
    for (const std::string& part : components(path)) {
        if (part == ".") continue;
        if (part == "..") {
            if (node->parent) node = node->parent;
            continue;
        }
        if (!node->directory) return nullptr;
        node = child(node, part);
        if (!node) return nullptr;
    }
    return node;
}

const FileSystem::Node* FileSystem::resolve(const std::string& path) const {
    if (path.empty()) return current_;
    const Node* node = (path.front() == '/' || path.front() == '\\') ? root_.get() : current_;
    for (const std::string& part : components(path)) {
        if (part == ".") continue;
        if (part == "..") {
            if (node->parent) node = node->parent;
            continue;
        }
        if (!node->directory) return nullptr;
        node = child(node, part);
        if (!node) return nullptr;
    }
    return node;
}

FileSystem::Node* FileSystem::resolveParent(const std::string& path, std::string& leaf,
                                            std::string& error) {
    std::vector<std::string> parts = components(path);
    if (parts.empty()) {
        error = "a file or directory name is required";
        return nullptr;
    }
    leaf = parts.back();
    parts.pop_back();
    if (!validName(leaf)) {
        error = "invalid name";
        return nullptr;
    }
    Node* node = (!path.empty() && (path.front() == '/' || path.front() == '\\'))
                     ? root_.get()
                     : current_;
    for (const std::string& part : parts) {
        if (part == ".") continue;
        if (part == "..") {
            if (node->parent) node = node->parent;
            continue;
        }
        node = child(node, part);
        if (!node || !node->directory) {
            error = "parent directory does not exist";
            return nullptr;
        }
    }
    return node;
}

bool FileSystem::validName(const std::string& name) {
    return !name.empty() && name != "." && name != ".." &&
           name.find('/') == std::string::npos && name.find('\\') == std::string::npos;
}

bool FileSystem::createFile(const std::string& path, std::string& error) {
    std::string name;
    Node* parent = resolveParent(path, name, error);
    if (!parent) return false;
    if (child(parent, name)) {
        error = "an entry with that name already exists";
        return false;
    }
    parent->children.push_back(std::make_unique<Node>(Node{name, false, "", parent, {}}));
    error.clear();
    return true;
}

bool FileSystem::createDirectory(const std::string& path, std::string& error) {
    std::string name;
    Node* parent = resolveParent(path, name, error);
    if (!parent) return false;
    if (child(parent, name)) {
        error = "an entry with that name already exists";
        return false;
    }
    parent->children.push_back(std::make_unique<Node>(Node{name, true, "", parent, {}}));
    error.clear();
    return true;
}

bool FileSystem::writeFile(const std::string& path, const std::string& data, bool append,
                           std::string& error) {
    Node* node = resolve(path);
    if (!node) {
        error = "file not found";
        return false;
    }
    if (node->directory) {
        error = "cannot write to a directory";
        return false;
    }
    if (append) node->data += data;
    else node->data = data;
    error.clear();
    return true;
}

bool FileSystem::readFile(const std::string& path, std::string& data,
                          std::string& error) const {
    const Node* node = resolve(path);
    if (!node) {
        error = "file not found";
        return false;
    }
    if (node->directory) {
        error = "cannot read a directory";
        return false;
    }
    data = node->data;
    error.clear();
    return true;
}

bool FileSystem::remove(const std::string& path, std::string& error) {
    Node* node = resolve(path);
    if (!node || node == root_.get()) {
        error = node ? "cannot remove the root directory" : "entry not found";
        return false;
    }
    if (node->directory && !node->children.empty()) {
        error = "directory is not empty";
        return false;
    }
    if (node == current_) {
        error = "cannot remove the current directory";
        return false;
    }
    Node* parent = node->parent;
    const auto it = std::find_if(parent->children.begin(), parent->children.end(),
                                 [node](const std::unique_ptr<Node>& entry) {
                                     return entry.get() == node;
                                 });
    parent->children.erase(it);
    error.clear();
    return true;
}

bool FileSystem::rename(const std::string& path, const std::string& newName,
                        std::string& error) {
    Node* node = resolve(path);
    if (!node || node == root_.get()) {
        error = node ? "cannot rename the root directory" : "entry not found";
        return false;
    }
    if (!validName(newName)) {
        error = "invalid new name";
        return false;
    }
    Node* existing = child(node->parent, newName);
    if (existing && existing != node) {
        error = "an entry with that name already exists";
        return false;
    }
    node->name = newName;
    error.clear();
    return true;
}

bool FileSystem::changeDirectory(const std::string& path, std::string& error) {
    Node* node = resolve(path);
    if (!node) {
        error = "directory not found";
        return false;
    }
    if (!node->directory) {
        error = "path is not a directory";
        return false;
    }
    current_ = node;
    error.clear();
    return true;
}

std::vector<FileInfo> FileSystem::list(const std::string& path, std::string& error) const {
    const Node* node = resolve(path);
    if (!node) {
        error = "path not found";
        return {};
    }
    if (!node->directory) {
        error.clear();
        return {{node->name, false, node->data.size()}};
    }
    std::vector<FileInfo> result;
    for (const auto& entry : node->children) {
        result.push_back({entry->name, entry->directory,
                          entry->directory ? entry->children.size() : entry->data.size()});
    }
    std::sort(result.begin(), result.end(), [](const FileInfo& a, const FileInfo& b) {
        if (a.directory != b.directory) return a.directory > b.directory;
        return a.name < b.name;
    });
    error.clear();
    return result;
}

std::string FileSystem::currentPath() const {
    if (current_ == root_.get()) return "/";
    std::vector<std::string> names;
    for (const Node* node = current_; node && node != root_.get(); node = node->parent) {
        names.push_back(node->name);
    }
    std::string path;
    for (auto it = names.rbegin(); it != names.rend(); ++it) path += "/" + *it;
    return path.empty() ? "/" : path;
}

} // namespace minios

