#include "crashreporter.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

#ifdef Q_OS_WIN
#include <windows.h>
#include <dbghelp.h>
#pragma comment(lib, "Dbghelp.lib")
#endif

namespace {
#ifdef Q_OS_WIN
LONG WINAPI topLevelFilter(EXCEPTION_POINTERS *exceptionInfo) {
    const QString root = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/logs/crash");
    QDir().mkpath(root);
    const QString stamp = QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMdd-HHmmss-zzz"));
    const QString dmpPath = root + QStringLiteral("/inkflow-") + stamp + QStringLiteral(".dmp");

    HANDLE dumpFile = CreateFileW(reinterpret_cast<LPCWSTR>(dmpPath.utf16()), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                                  FILE_ATTRIBUTE_NORMAL, nullptr);
    if (dumpFile != INVALID_HANDLE_VALUE) {
        MINIDUMP_EXCEPTION_INFORMATION info;
        info.ThreadId = GetCurrentThreadId();
        info.ExceptionPointers = exceptionInfo;
        info.ClientPointers = FALSE;
        MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), dumpFile, MiniDumpNormal, &info, nullptr, nullptr);
        CloseHandle(dumpFile);
    }

    QJsonObject meta;
    meta.insert(QStringLiteral("capturedAtUtc"), QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs));
    meta.insert(QStringLiteral("application"), QCoreApplication::applicationName());
    meta.insert(QStringLiteral("version"), QCoreApplication::applicationVersion());
    meta.insert(QStringLiteral("dumpPath"), dmpPath);
    meta.insert(QStringLiteral("pid"), static_cast<int>(GetCurrentProcessId()));

    QFile manifest(root + QStringLiteral("/latest-crash.json"));
    if (manifest.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        manifest.write(QJsonDocument(meta).toJson(QJsonDocument::Indented));
        manifest.close();
    }
    return EXCEPTION_EXECUTE_HANDLER;
}
#endif
} // namespace

void CrashReporter::install() {
#ifdef Q_OS_WIN
    SetUnhandledExceptionFilter(topLevelFilter);
#endif
}
