#pragma once

#include <QObject>

class TaskListModel;

class ExportManager final : public QObject {
    Q_OBJECT

public:
    explicit ExportManager(TaskListModel *model, QObject *parent = nullptr);

    bool exportJson(const QString &filePath) const;
    bool exportCsv(const QString &filePath) const;
    bool importJson(const QString &filePath);

private:
    TaskListModel *m_model = nullptr;
};
