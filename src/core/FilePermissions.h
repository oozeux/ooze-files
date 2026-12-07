#pragma once

#include <QString>

namespace FilePermissions {

constexpr int kOwnerRead = 0400;
constexpr int kOwnerWrite = 0200;
constexpr int kOwnerExecute = 0100;
constexpr int kGroupRead = 0040;
constexpr int kGroupWrite = 0020;
constexpr int kGroupExecute = 0010;
constexpr int kOtherRead = 0004;
constexpr int kOtherWrite = 0002;
constexpr int kOtherExecute = 0001;
constexpr int kAllExecute = kOwnerExecute | kGroupExecute | kOtherExecute;
constexpr int kAllBits = 0777;

int modeOf(const QString &path);

bool setMode(const QString &path, int mode, QString *error);

bool setExecutable(const QString &path, bool enabled, QString *error);

bool canChange(const QString &path);

QString symbolic(int mode);

QString octal(int mode);

}
