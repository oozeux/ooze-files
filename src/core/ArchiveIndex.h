#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace ArchiveIndex {

enum class Kind : std::uint8_t {
    File,
    Directory,
    Symlink,
    Other,
};

struct Raw
{
    std::string path;
    Kind kind = Kind::File;
    std::int64_t size = -1;
    std::int64_t mtime = 0;
    std::uint32_t mode = 0;
    bool encrypted = false;
    std::string link;
};

struct Node
{
    std::string path;
    std::string name;
    Kind kind = Kind::File;
    std::int64_t size = -1;
    std::int64_t mtime = 0;
    std::uint32_t mode = 0;
    bool encrypted = false;
    bool implicit = false;
    std::string link;
};

bool normalize(std::string_view raw, std::string *out);

class Index
{
public:
    void add(Raw raw);

    [[nodiscard]] const std::vector<Node> &nodes() const { return m_nodes; }
    [[nodiscard]] const std::vector<int> *children(const std::string &directory) const;
    [[nodiscard]] const Node *find(const std::string &path) const;
    [[nodiscard]] bool isDirectory(const std::string &path) const;
    [[nodiscard]] std::size_t size() const { return m_nodes.size(); }

private:
    int append(Node node);

    std::vector<Node> m_nodes;
    std::unordered_map<std::string, int> m_byPath;
    std::unordered_map<std::string, std::vector<int>> m_children;
};

}
