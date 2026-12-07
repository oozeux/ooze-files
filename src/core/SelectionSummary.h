#pragma once

#include <QDateTime>
#include <QString>
#include <QVector>

#include <array>

namespace SelectionSummary {

enum class Category {
    Images,
    Documents,
    Audio,
    Video,
    Archives,
    Other
};

constexpr int kCategoryCount = 6;

struct Item
{
    bool isDirectory = false;
    qint64 size = -1;
    QString mime;
    QDateTime modified;
};

struct Totals
{
    int files = 0;
    int folders = 0;
    qint64 bytes = 0;
    bool incomplete = false;
    std::array<int, kCategoryCount> categories{};
    QDateTime newest;
    QDateTime oldest;
};

Category categoryOf(const QString &mime);

QString categoryId(Category category);

Totals summarize(const QVector<Item> &items);

}
