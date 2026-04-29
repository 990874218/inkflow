#include "exportmanager.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTextStream>

#include "core/task.h"
#include "core/tasklistmodel.h"

ExportManager::ExportManager(TaskListModel *model, QObject *parent) : QObject(parent), m_model(model) {}

bool ExportManager::exportJson(const QString &filePath) const {
    if (!m_model) {
        return false;
    }
    QJsonArray items;
    for (int row = 0; row < m_model->rowCount(); ++row) {
        const Task t = m_model->taskAtRow(row);
        QJsonObject o;
        o.insert(QStringLiteral("title"), t.title);
        o.insert(QStringLiteral("description"), t.description);
        o.insert(QStringLiteral("priority"), t.priority);
        o.insert(QStringLiteral("listName"), t.listName);
        o.insert(QStringLiteral("completed"), t.completed);
        o.insert(QStringLiteral("starred"), t.starred);
        o.insert(QStringLiteral("dueDate"), t.dueDate.toUTC().toString(Qt::ISODateWithMs));
        items.push_back(o);
    }
    QFile f(filePath);
    if (!f.open(QIODevice::WriteOnly)) {
        return false;
    }
    f.write(QJsonDocument(items).toJson(QJsonDocument::Indented));
    return true;
}

bool ExportManager::exportCsv(const QString &filePath) const {
    if (!m_model) {
        return false;
    }
    QFile f(filePath);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }
    QTextStream out(&f);
    out << "title,description,priority,listName,completed,starred,dueDate\n";
    for (int row = 0; row < m_model->rowCount(); ++row) {
        const Task t = m_model->taskAtRow(row);
        QString escapedTitle = t.title;
        QString escapedDescription = t.description;
        QString escapedListName = t.listName;
        escapedTitle.replace('"', "\"\"");
        escapedDescription.replace('"', "\"\"");
        escapedListName.replace('"', "\"\"");

        out << '"' << escapedTitle << "\","
            << '"' << escapedDescription << "\","
            << t.priority << ","
            << '"' << escapedListName << "\","
            << (t.completed ? 1 : 0) << ","
            << (t.starred ? 1 : 0) << ","
            << t.dueDate.toUTC().toString(Qt::ISODateWithMs) << "\n";
    }
    return true;
}

bool ExportManager::importJson(const QString &filePath) {
    if (!m_model) {
        return false;
    }
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly)) {
        return false;
    }
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isArray()) {
        return false;
    }
    const QJsonArray arr = doc.array();
    for (const QJsonValue &v : arr) {
        if (!v.isObject()) {
            continue;
        }
        const QJsonObject o = v.toObject();
        const QString title = o.value(QStringLiteral("title")).toString().trimmed();
        if (title.isEmpty()) {
            continue;
        }
        Task created;
        if (!m_model->addTaskWithUndo(created, title)) {
            continue;
        }
        m_model->updateTaskDetails(created.id,
                                   o.value(QStringLiteral("description")).toString(),
                                   o.value(QStringLiteral("priority")).toInt(),
                                   QDateTime::fromString(o.value(QStringLiteral("dueDate")).toString(), Qt::ISODate),
                                   o.value(QStringLiteral("listName")).toString(),
                                   o.value(QStringLiteral("starred")).toBool(),
                                   QDateTime());
    }
    return true;
}
