#pragma once

#include <memory>
#include <string>
#include <vector>

namespace minios {

struct FileInfo {
    std::string name;
    bool directory{};
    std::size_t size{};
};

class FileSystem {
public:
    FileSystem();
    bool createFile(const std::string& path, std::string& error);
    bool createDirectory(const std::string& path, std::string& error);
    bool writeFile(const std::string& path, const std::string& data, bool append,
                   std::string& error);
    bool readFile(const std::string& path, std::string& data, std::string& error) const;
    bool remove(const std::string& path, std::string& error);
    bool rename(const std::string& path, const std::string& newName, std::string& error);
    bool changeDirectory(const std::string& path, std::string& error);
    std::vector<FileInfo> list(const std::string& path, std::string& error) const;
    std::string currentPath() const;

private:
    struct Node {
        std::string name;
        bool directory;
        std::string data;
        Node* parent;
        std::vector<std::unique_ptr<Node>> children;
    };

    Node* resolve(const std::string& path);
    const Node* resolve(const std::string& path) const;
    Node* resolveParent(const std::string& path, std::string& leaf, std::string& error);
    static std::vector<std::string> components(const std::string& path);
    static Node* child(Node* node, const std::string& name);
    static const Node* child(const Node* node, const std::string& name);
    static bool validName(const std::string& name);

    std::unique_ptr<Node> root_;
    Node* current_;
};

} // namespace minios

