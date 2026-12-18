#pragma once
#include <QString>
namespace duosound { class Logger { public: static void info(const QString& message); static void warning(const QString& message); static void error(const QString& message); }; }
