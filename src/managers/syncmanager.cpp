#include "syncmanager.h"

#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include "core/task.h"
#include "core/taskdatabase.h"
#include "core/tasklistmodel.h"

SyncManager::SyncManager(TaskDatabase *db, TaskListModel *model, QObject *parent)
    : QObject(parent), m_db(db), m_model(model) {}

bool SyncManager::exportSnapshot(const QString &filePath) {
    if (!m_model || !m_db) {
        return false;
    }
    QJsonArray items;
    for (int row = 0; row < m_model->rowCount(); ++row) {
        const Task t = m_model->taskAtRow(row);
        QJsonObject o;
        o.insert(QStringLiteral("id"), t.id);
        o.insert(QStringLiteral("title"), t.title);
        o.insert(QStringLiteral("description"), t.description);
        o.insert(QStringLiteral("priority"), t.priority);
        o.insert(QStringLiteral("listName"), t.listName);
        o.insert(QStringLiteral("starred"), t.starred);
        o.insert(QStringLiteral("completed"), t.completed);
        o.insert(QStringLiteral("createdAt"), t.createdAt.toUTC().toString(Qt::ISODateWithMs));
        o.insert(QStringLiteral("updatedAt"), t.updatedAt.toUTC().toString(Qt::ISODateWithMs));
        o.insert(QStringLiteral("dueDate"), t.dueDate.toUTC().toString(Qt::ISODateWithMs));
        items.push_back(o);
    }
    QJsonObject root;
    root.insert(QStringLiteral("tasks"), items);
    const QString cursor = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
    root.insert(QStringLiteral("cursor"), cursor);

    QFile f(filePath);
    if (!f.open(QIODevice::WriteOnly)) {
        return false;
    }
    f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    if (!m_db->saveSyncCursor(cursor)) {
        return false;
    }
    emit syncCompleted(cursor);
    return true;
}

bool SyncManager::importSnapshot(const QString &filePath) {
    if (!m_model || !m_db) {
        return false;
    }
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly)) {
        return false;
    }
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        return false;
    }
    const QJsonObject root = doc.object();
    const QJsonArray tasks = root.value(QStringLiteral("tasks")).toArray();
    for (const QJsonValue &v : tasks) {
        if (!v.isObject()) {
            continue;
        }
        const QJsonObject o = v.toObject();
        Task t;
        t.id = o.value(QStringLiteral("id")).toInt(-1);
        t.title = o.value(QStringLiteral("title")).toString().trimmed();
        if (t.id < 0 || t.title.isEmpty()) {
            continue;
        }
        t.description = o.value(QStringLiteral("description")).toString();
        t.priority = o.value(QStringLiteral("priority")).toInt();
        t.listName = o.value(QStringLiteral("listName")).toString(QStringLiteral("默认"));
        t.starred = o.value(QStringLiteral("starred")).toBool();
        t.completed = o.value(QStringLiteral("completed")).toBool();
        t.createdAt = QDateTime::fromString(o.value(QStringLiteral("createdAt")).toString(), Qt::ISODate);
        t.updatedAt = QDateTime::fromString(o.value(QStringLiteral("updatedAt")).toString(), Qt::ISODate);
        t.dueDate = QDateTime::fromString(o.value(QStringLiteral("dueDate")).toString(), Qt::ISODate);
        m_model->restoreTask(t);
    }
    const QString cursor = root.value(QStringLiteral("cursor")).toString();
    if (!cursor.isEmpty()) {
        m_db->saveSyncCursor(cursor);
        emit syncCompleted(cursor);
    }
    return true;
}

QString SyncManager::currentCursor() const {
    if (!m_db) {
        return {};
    }
    return m_db->loadSyncCursor();
}
