#include "DuoSound/Logger.h"
#include <QDebug>
namespace duosound { void Logger::info(const QString& m) { qInfo().noquote() << "JOR:" << m; } void Logger::warning(const QString& m) { qWarning().noquote() << "JOR:" << m; } void Logger::error(const QString& m) { qCritical().noquote() << "JOR:" << m; } }
