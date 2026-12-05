#include "core/ArchiveIndex.h"

#include <utility>

namespace ArchiveIndex {

namespace {

std::string parentOf(const std::string &path)
{
    const std::size_t slash = path.rfind('/');
    return slash == std::string::npos ? std::string() : path.substr(0, slash);
}

std::string nameOf(const std::string &path)
{
    const std::size_t slash = path.rfind('/');
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

}

bool normalize(std::string_view raw, std::string *out)
{
    std::string result;
    result.reserve(raw.size());

    std::size_t start = 0;
    while (start <= raw.size()) {
        std::size_t end = raw.find('/', start);
        if (end == std::string_view::npos)
            end = raw.size();

        const std::string_view part = raw.substr(start, end - start);
        if (part == "..")
            return false;

        if (!part.empty() && part != ".") {
            if (!result.empty())
                result.push_back('/');
            result.append(part);
        }

        start = end + 1;
    }

    if (result.empty())
        return false;

    *out = std::move(result);
    return true;
}

int Index::append(Node node)
{
    const int index = static_cast<int>(m_nodes.size());
    const std::string parent = parentOf(node.path);
    m_byPath.emplace(node.path, index);
    m_children[parent].push_back(index);
    m_nodes.push_back(std::move(node));
    return index;
}

void Index::add(Raw raw)
{
    std::string path;
    if (!normalize(raw.path, &path))
        return;

    std::vector<std::string> missing;
    std::string ancestor = parentOf(path);
    while (!ancestor.empty()) {
        const auto found = m_byPath.find(ancestor);
        if (found != m_byPath.end()) {
            if (m_nodes[found->second].kind != Kind::Directory)
                return;
            break;
        }
        missing.push_back(ancestor);
        ancestor = parentOf(ancestor);
    }

    const auto existing = m_byPath.find(path);
    if (existing != m_byPath.end()) {
        Node &node = m_nodes[existing->second];
        if (raw.kind == Kind::Directory) {
            if (node.kind != Kind::Directory)
                return;
            node.implicit = false;
            node.mtime = raw.mtime;
            node.mode = raw.mode;
            return;
        }

        if (node.kind == Kind::Directory)
            return;

        node.kind = raw.kind;
        node.size = raw.size;
        node.mtime = raw.mtime;
        node.mode = raw.mode;
        node.encrypted = raw.encrypted;
        node.link = std::move(raw.link);
        return;
    }

    for (auto it = missing.rbegin(); it != missing.rend(); ++it) {
        Node directory;
        directory.path = *it;
        directory.name = nameOf(*it);
        directory.kind = Kind::Directory;
        directory.implicit = true;
        append(std::move(directory));
    }

    Node node;
    node.path = std::move(path);
    node.name = nameOf(node.path);
    node.kind = raw.kind;
    node.size = raw.kind == Kind::Directory ? -1 : raw.size;
    node.mtime = raw.mtime;
    node.mode = raw.mode;
    node.encrypted = raw.encrypted;
    node.link = std::move(raw.link);
    append(std::move(node));
}

const std::vector<int> *Index::children(const std::string &directory) const
{
    const auto it = m_children.find(directory);
    return it == m_children.end() ? nullptr : &it->second;
}

const Node *Index::find(const std::string &path) const
{
    const auto it = m_byPath.find(path);
    return it == m_byPath.end() ? nullptr : &m_nodes[it->second];
}

bool Index::isDirectory(const std::string &path) const
{
    if (path.empty())
        return true;
    const Node *node = find(path);
    return node && node->kind == Kind::Directory;
}

}
