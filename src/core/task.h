#pragma once

#include <QDateTime>
#include <QString>

struct Task {
    int id = -1;
    QString title;
    QString description;
    int priority = 0;
    QDateTime createdAt;
    QDateTime updatedAt;
    QDateTime dueDate;
    bool completed = false;
    QDateTime completedAt;
    QString listName = QStringLiteral("默认");
    bool starred = false;
    QDateTime reminderAt;
    bool reminderAcknowledged = true;
    int sortOrder = 0;
};

