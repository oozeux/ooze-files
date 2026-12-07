#pragma once

#include <QString>

namespace Executable {

enum class Kind {
    None,
    Binary,
    Script
};

Kind kindOf(const QString &path);

bool isRunnable(const QString &path);

bool run(const QString &path, QString *error);

bool makeRunnable(const QString &path, QString *error);

}
