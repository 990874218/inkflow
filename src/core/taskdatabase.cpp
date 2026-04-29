#include "taskdatabase.h"

#include <QDir>
#include <QFileInfo>
#include <QMetaType>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QUuid>

namespace {
constexpr auto kConnectionNamePrefix = "inkflow_";
constexpr int kSchemaVersion = 3;
}

TaskDatabase::TaskDatabase(QObject *parent) : QObject(parent) {
    const QString connectionName = QString::fromLatin1(kConnectionNamePrefix) + QUuid::createUuid().toString(QUuid::WithoutBraces);
    m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName);
}

bool TaskDatabase::open() {
    if (m_db.isOpen()) {
        return true;
    }

    const QString path = dbPath();
    QDir().mkpath(QFileInfo(path).absolutePath());

    m_db.setDatabaseName(path);
    if (!m_db.open()) {
        m_lastError = m_db.lastError();
        return false;
    }

    if (!configureConnectionPragmas()) {
        return false;
    }

    if (!ensureSchema()) {
        return false;
    }

    return true;
}

bool TaskDatabase::configureConnectionPragmas() {
    QSqlQuery q(m_db);
    if (!q.exec(QStringLiteral("PRAGMA journal_mode=WAL"))) {
        m_lastError = q.lastError();
        return false;
    }
    if (!q.exec(QStringLiteral("PRAGMA synchronous=NORMAL"))) {
        m_lastError = q.lastError();
        return false;
    }
    if (!q.exec(QStringLiteral("PRAGMA temp_store=MEMORY"))) {
        m_lastError = q.lastError();
        return false;
    }
    if (!q.exec(QStringLiteral("PRAGMA foreign_keys=ON"))) {
        m_lastError = q.lastError();
        return false;
    }
    return true;
}

bool TaskDatabase::isOpen() const {
    return m_db.isOpen();
}

QString TaskDatabase::lastErrorText() const {
    return m_lastError.text();
}

QString TaskDatabase::dbPath() const {
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(base).filePath(QStringLiteral("inkflow.db"));
}

QString TaskDatabase::iso(const QDateTime &dt) const {
    if (!dt.isValid()) {
        return {};
    }
    return dt.toUTC().toString(Qt::ISODateWithMs);
}

QDateTime TaskDatabase::fromIso(const QString &s) const {
    if (s.trimmed().isEmpty()) {
        return {};
    }
    QDateTime dt = QDateTime::fromString(s, Qt::ISODateWithMs);
    if (!dt.isValid()) {
        dt = QDateTime::fromString(s, Qt::ISODate);
    }
    if (dt.isValid() && dt.timeSpec() == Qt::LocalTime) {
        dt = dt.toUTC();
    }
    return dt;
}

bool TaskDatabase::ensureSchema() {
    QSqlQuery q(m_db);
    if (!q.exec(QStringLiteral(R"sql(
CREATE TABLE IF NOT EXISTS tasks (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    title TEXT NOT NULL,
    description TEXT DEFAULT '',
    priority INTEGER DEFAULT 0,
    created_at TEXT NOT NULL,
    updated_at TEXT NOT NULL,
    due_date TEXT,
    completed INTEGER DEFAULT 0,
    completed_at TEXT,
    list_name TEXT DEFAULT '默认',
    starred INTEGER DEFAULT 0,
    reminder_at TEXT,
    reminder_acknowledged INTEGER DEFAULT 1,
    sort_order INTEGER DEFAULT 0
);
)sql"))) {
        m_lastError = q.lastError();
        return false;
    }
    if (!q.exec(QStringLiteral(R"sql(
CREATE TABLE IF NOT EXISTS focus_sessions (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    task_id INTEGER,
    start_time TEXT NOT NULL,
    end_time TEXT,
    duration_minutes INTEGER DEFAULT 0,
    FOREIGN KEY(task_id) REFERENCES tasks(id) ON DELETE SET NULL
);
)sql"))) {
        m_lastError = q.lastError();
        return false;
    }
    if (!q.exec(QStringLiteral(R"sql(
CREATE TABLE IF NOT EXISTS app_meta (
    k TEXT PRIMARY KEY,
    v TEXT
);
)sql"))) {
        m_lastError = q.lastError();
        return false;
    }

    if (!migrateToLatestSchema()) {
        return false;
    }
    return ensureIndexes();
}

bool TaskDatabase::ensureIndexes() {
    QSqlQuery q(m_db);
    const QStringList statements = {
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_tasks_completed ON tasks(completed)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_tasks_sort_order ON tasks(sort_order)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_tasks_priority ON tasks(priority)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_tasks_due_date ON tasks(due_date)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_tasks_list_name ON tasks(list_name)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_tasks_starred ON tasks(starred)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_tasks_reminder_at ON tasks(reminder_at)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_focus_task_id ON focus_sessions(task_id)"),
        QStringLiteral("CREATE INDEX IF NOT EXISTS idx_focus_start_time ON focus_sessions(start_time)"),
    };
    for (const QString &s : statements) {
        if (!q.exec(s)) {
            m_lastError = q.lastError();
            return false;
        }
    }
    return true;
}

bool TaskDatabase::migrateToLatestSchema() {
    int version = schemaVersion();
    if (version < 0) {
        return false;
    }
    if (version == 0) {
        version = 1;
        if (!setSchemaVersion(version)) {
            return false;
        }
    }

    if (version < 2) {
        if (!addColumnIfMissing(QStringLiteral("tasks"), QStringLiteral("description"), QStringLiteral("TEXT DEFAULT ''")) ||
            !addColumnIfMissing(QStringLiteral("tasks"), QStringLiteral("priority"), QStringLiteral("INTEGER DEFAULT 0")) ||
            !addColumnIfMissing(QStringLiteral("tasks"), QStringLiteral("due_date"), QStringLiteral("TEXT")) ||
            !addColumnIfMissing(QStringLiteral("tasks"), QStringLiteral("list_name"), QStringLiteral("TEXT DEFAULT '默认'")) ||
            !addColumnIfMissing(QStringLiteral("tasks"), QStringLiteral("starred"), QStringLiteral("INTEGER DEFAULT 0")) ||
            !addColumnIfMissing(QStringLiteral("tasks"), QStringLiteral("reminder_at"), QStringLiteral("TEXT")) ||
            !addColumnIfMissing(QStringLiteral("tasks"), QStringLiteral("reminder_acknowledged"), QStringLiteral("INTEGER DEFAULT 1"))) {
            return false;
        }
        if (!setSchemaVersion(2)) {
            return false;
        }
    }
    if (version < 3) {
        QSqlQuery q(m_db);
        if (!q.exec(QStringLiteral(R"sql(
CREATE TABLE IF NOT EXISTS focus_sessions (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    task_id INTEGER,
    start_time TEXT NOT NULL,
    end_time TEXT,
    duration_minutes INTEGER DEFAULT 0,
    FOREIGN KEY(task_id) REFERENCES tasks(id) ON DELETE SET NULL
);
)sql"))) {
            m_lastError = q.lastError();
            return false;
        }
        if (!q.exec(QStringLiteral(R"sql(
CREATE TABLE IF NOT EXISTS app_meta (
    k TEXT PRIMARY KEY,
    v TEXT
);
)sql"))) {
            m_lastError = q.lastError();
            return false;
        }
        if (!setSchemaVersion(3)) {
            return false;
        }
    }

    if (schemaVersion() != kSchemaVersion && !setSchemaVersion(kSchemaVersion)) {
        return false;
    }
    return true;
}

int TaskDatabase::schemaVersion() const {
    QSqlQuery q(m_db);
    if (!q.exec(QStringLiteral("PRAGMA user_version"))) {
        m_lastError = q.lastError();
        return -1;
    }
    if (!q.next()) {
        return 0;
    }
    return q.value(0).toInt();
}

bool TaskDatabase::setSchemaVersion(int version) {
    QSqlQuery q(m_db);
    if (!q.exec(QStringLiteral("PRAGMA user_version = %1").arg(version))) {
        m_lastError = q.lastError();
        return false;
    }
    return true;
}

bool TaskDatabase::addColumnIfMissing(const QString &table, const QString &column, const QString &definition) {
    QSqlQuery check(m_db);
    if (!check.exec(QStringLiteral("PRAGMA table_info(%1)").arg(table))) {
        m_lastError = check.lastError();
        return false;
    }
    while (check.next()) {
        if (check.value(1).toString() == column) {
            return true;
        }
    }
    QSqlQuery alter(m_db);
    if (!alter.exec(QStringLiteral("ALTER TABLE %1 ADD COLUMN %2 %3").arg(table, column, definition))) {
        m_lastError = alter.lastError();
        return false;
    }
    return true;
}

QList<Task> TaskDatabase::fetchAllTasks() const {
    QList<Task> out;
    if (!m_db.isOpen()) {
        return out;
    }

    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(R"sql(
SELECT id, title, description, priority, created_at, updated_at, due_date, completed, completed_at, list_name, starred, reminder_at, reminder_acknowledged, sort_order
FROM tasks
)sql"));
    if (!q.exec()) {
        m_lastError = q.lastError();
        return out;
    }

    while (q.next()) {
        Task t;
        t.id = q.value(0).toInt();
        t.title = q.value(1).toString();
        t.description = q.value(2).toString();
        t.priority = q.value(3).toInt();
        t.createdAt = fromIso(q.value(4).toString());
        t.updatedAt = fromIso(q.value(5).toString());
        t.dueDate = fromIso(q.value(6).toString());
        t.completed = q.value(7).toInt() != 0;
        t.completedAt = fromIso(q.value(8).toString());
        t.listName = q.value(9).toString();
        t.starred = q.value(10).toInt() != 0;
        t.reminderAt = fromIso(q.value(11).toString());
        t.reminderAcknowledged = q.value(12).toInt() != 0;
        t.sortOrder = q.value(13).toInt();
        out.push_back(std::move(t));
    }
    return out;
}

QList<Task> TaskDatabase::fetchCompletedTasks() const {
    QList<Task> out;
    if (!m_db.isOpen()) {
        return out;
    }

    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(R"sql(
SELECT id, title, description, priority, created_at, updated_at, due_date, completed, completed_at, list_name, starred, reminder_at, reminder_acknowledged, sort_order
FROM tasks
WHERE completed = 1
)sql"));
    if (!q.exec()) {
        m_lastError = q.lastError();
        return out;
    }

    while (q.next()) {
        Task t;
        t.id = q.value(0).toInt();
        t.title = q.value(1).toString();
        t.description = q.value(2).toString();
        t.priority = q.value(3).toInt();
        t.createdAt = fromIso(q.value(4).toString());
        t.updatedAt = fromIso(q.value(5).toString());
        t.dueDate = fromIso(q.value(6).toString());
        t.completed = q.value(7).toInt() != 0;
        t.completedAt = fromIso(q.value(8).toString());
        t.listName = q.value(9).toString();
        t.starred = q.value(10).toInt() != 0;
        t.reminderAt = fromIso(q.value(11).toString());
        t.reminderAcknowledged = q.value(12).toInt() != 0;
        t.sortOrder = q.value(13).toInt();
        out.push_back(std::move(t));
    }
    return out;
}

bool TaskDatabase::countTaskStats(int &total, int &pending) const {
    total = 0;
    pending = 0;
    if (!m_db.isOpen()) {
        return false;
    }
    QSqlQuery q(m_db);
    if (!q.exec(QStringLiteral("SELECT COUNT(*), COALESCE(SUM(CASE WHEN completed = 0 THEN 1 ELSE 0 END), 0) FROM tasks"))) {
        m_lastError = q.lastError();
        return false;
    }
    if (!q.next()) {
        return true;
    }
    total = q.value(0).toInt();
    pending = q.value(1).toInt();
    return true;
}

int TaskDatabase::countTasks() const {
    if (!m_db.isOpen()) {
        return 0;
    }
    QSqlQuery q(m_db);
    if (!q.exec(QStringLiteral("SELECT COUNT(*) FROM tasks"))) {
        m_lastError = q.lastError();
        return 0;
    }
    if (!q.next()) {
        return 0;
    }
    return q.value(0).toInt();
}

int TaskDatabase::countPendingTasks() const {
    if (!m_db.isOpen()) {
        return 0;
    }
    QSqlQuery q(m_db);
    if (!q.exec(QStringLiteral("SELECT COUNT(*) FROM tasks WHERE completed = 0"))) {
        m_lastError = q.lastError();
        return 0;
    }
    if (!q.next()) {
        return 0;
    }
    return q.value(0).toInt();
}

QList<Task> TaskDatabase::fetchTasksPage(int offset, int limit, SortMode sortMode) const {
    QList<Task> out;
    if (!m_db.isOpen()) {
        return out;
    }

    offset = qMax(0, offset);
    limit = qMax(1, limit);

    QString orderClause;
    switch (sortMode) {
        case SortMode::Manual:
            orderClause = QStringLiteral("sort_order ASC, created_at ASC");
            break;
        case SortMode::CreatedAt:
            orderClause = QStringLiteral("created_at ASC");
            break;
        case SortMode::Priority:
            orderClause = QStringLiteral("priority DESC, created_at ASC");
            break;
        case SortMode::DueDate:
            // Valid due_date first, then earlier due_date, then created_at.
            orderClause = QStringLiteral("(due_date IS NULL) ASC, due_date ASC, created_at ASC");
            break;
        default:
            orderClause = QStringLiteral("created_at ASC");
            break;
    }

    const QString sql = QStringLiteral(R"sql(
        SELECT id, title, description, priority, created_at, updated_at, due_date, completed, completed_at, list_name, starred,
               reminder_at, reminder_acknowledged, sort_order
        FROM tasks
        ORDER BY completed ASC, %1
        LIMIT ? OFFSET ?
    )sql").arg(orderClause);

    QSqlQuery q(m_db);
    q.prepare(sql);
    q.addBindValue(limit);
    q.addBindValue(offset);
    if (!q.exec()) {
        m_lastError = q.lastError();
        return out;
    }

    while (q.next()) {
        Task t;
        t.id = q.value(0).toInt();
        t.title = q.value(1).toString();
        t.description = q.value(2).toString();
        t.priority = q.value(3).toInt();
        t.createdAt = fromIso(q.value(4).toString());
        t.updatedAt = fromIso(q.value(5).toString());
        t.dueDate = fromIso(q.value(6).toString());
        t.completed = q.value(7).toInt() != 0;
        t.completedAt = fromIso(q.value(8).toString());
        t.listName = q.value(9).toString();
        t.starred = q.value(10).toInt() != 0;
        t.reminderAt = fromIso(q.value(11).toString());
        t.reminderAcknowledged = q.value(12).toInt() != 0;
        t.sortOrder = q.value(13).toInt();
        out.push_back(std::move(t));
    }
    return out;
}

bool TaskDatabase::insertTask(Task &task) {
    if (!m_db.isOpen()) {
        m_lastError = QSqlError(QStringLiteral("db_not_open"),
                                QStringLiteral("Database connection is not open"),
                                QSqlError::ConnectionError);
        return false;
    }

    task.createdAt = QDateTime::currentDateTimeUtc();
    task.updatedAt = task.createdAt;
    if (task.sortOrder == 0) {
        task.sortOrder = static_cast<int>(task.createdAt.toSecsSinceEpoch());
    }

    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(R"sql(
INSERT INTO tasks(title, description, priority, created_at, updated_at, due_date, completed, completed_at, list_name, starred, reminder_at, reminder_acknowledged, sort_order)
VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
)sql"));
    q.addBindValue(task.title);
    q.addBindValue(task.description);
    q.addBindValue(task.priority);
    q.addBindValue(iso(task.createdAt));
    q.addBindValue(iso(task.updatedAt));
    q.addBindValue(iso(task.dueDate));
    q.addBindValue(task.completed ? 1 : 0);
    q.addBindValue(iso(task.completedAt));
    q.addBindValue(task.listName);
    q.addBindValue(task.starred ? 1 : 0);
    q.addBindValue(iso(task.reminderAt));
    q.addBindValue(task.reminderAcknowledged ? 1 : 0);
    q.addBindValue(task.sortOrder);

    if (!q.exec()) {
        m_lastError = q.lastError();
        return false;
    }

    task.id = q.lastInsertId().toInt();
    return true;
}

bool TaskDatabase::upsertTask(const Task &task) {
    if (!m_db.isOpen()) {
        m_lastError = QSqlError(QStringLiteral("db_not_open"),
                                QStringLiteral("Database connection is not open"),
                                QSqlError::ConnectionError);
        return false;
    }
    if (task.id < 0) {
        m_lastError = QSqlError(QStringLiteral("invalid_task_id"),
                                QStringLiteral("Task id must be >= 0 for upsert"),
                                QSqlError::StatementError);
        return false;
    }

    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(R"sql(
INSERT INTO tasks(id, title, description, priority, created_at, updated_at, due_date, completed, completed_at, list_name, starred, reminder_at, reminder_acknowledged, sort_order)
VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
ON CONFLICT(id) DO UPDATE SET
  title = excluded.title,
  description = excluded.description,
  priority = excluded.priority,
  created_at = excluded.created_at,
  updated_at = excluded.updated_at,
  due_date = excluded.due_date,
  completed = excluded.completed,
  completed_at = excluded.completed_at,
  list_name = excluded.list_name,
  starred = excluded.starred,
  reminder_at = excluded.reminder_at,
  reminder_acknowledged = excluded.reminder_acknowledged,
  sort_order = excluded.sort_order
)sql"));
    q.addBindValue(task.id);
    q.addBindValue(task.title);
    q.addBindValue(task.description);
    q.addBindValue(task.priority);
    q.addBindValue(iso(task.createdAt));
    q.addBindValue(iso(task.updatedAt));
    q.addBindValue(iso(task.dueDate));
    q.addBindValue(task.completed ? 1 : 0);
    q.addBindValue(iso(task.completedAt));
    q.addBindValue(task.listName);
    q.addBindValue(task.starred ? 1 : 0);
    q.addBindValue(iso(task.reminderAt));
    q.addBindValue(task.reminderAcknowledged ? 1 : 0);
    q.addBindValue(task.sortOrder);

    if (!q.exec()) {
        m_lastError = q.lastError();
        return false;
    }
    return true;
}

bool TaskDatabase::updateTaskTitle(int taskId, const QString &title) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(R"sql(
UPDATE tasks SET title = ?, updated_at = ? WHERE id = ?
)sql"));
    q.addBindValue(title);
    q.addBindValue(iso(QDateTime::currentDateTimeUtc()));
    q.addBindValue(taskId);
    if (!q.exec()) {
        m_lastError = q.lastError();
        return false;
    }
    return true;
}

bool TaskDatabase::updateTaskCompleted(int taskId, bool completed, const QDateTime &completedAt) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(R"sql(
UPDATE tasks
SET completed = ?, completed_at = ?, updated_at = ?
WHERE id = ?
)sql"));
    q.addBindValue(completed ? 1 : 0);
    q.addBindValue(iso(completedAt));
    q.addBindValue(iso(QDateTime::currentDateTimeUtc()));
    q.addBindValue(taskId);
    if (!q.exec()) {
        m_lastError = q.lastError();
        return false;
    }
    return true;
}

bool TaskDatabase::updateTaskOrder(const QList<Task> &orderedTasks) {
    if (orderedTasks.isEmpty()) {
        return true;
    }
    if (!m_db.transaction()) {
        m_lastError = m_db.lastError();
        return false;
    }
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE tasks SET sort_order = ?, updated_at = ? WHERE id = ?"));
    const QString nowIso = iso(QDateTime::currentDateTimeUtc());
    for (const Task &task : orderedTasks) {
        q.addBindValue(task.sortOrder);
        q.addBindValue(nowIso);
        q.addBindValue(task.id);
        if (!q.exec()) {
            m_lastError = q.lastError();
            m_db.rollback();
            return false;
        }
        q.finish();
    }
    return m_db.commit();
}

bool TaskDatabase::deleteTask(int taskId) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("DELETE FROM tasks WHERE id = ?"));
    q.addBindValue(taskId);
    if (!q.exec()) {
        m_lastError = q.lastError();
        return false;
    }
    return true;
}

bool TaskDatabase::deleteCompletedTasks() {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("DELETE FROM tasks WHERE completed = 1"));
    if (!q.exec()) {
        m_lastError = q.lastError();
        return false;
    }
    return true;
}

QList<Task> TaskDatabase::fetchReminderCandidates(const QDateTime &nowUtc) const {
    QList<Task> out;
    if (!m_db.isOpen()) {
        return out;
    }
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(R"sql(
SELECT id, title, description, priority, created_at, updated_at, due_date, completed, completed_at, list_name, starred, reminder_at, reminder_acknowledged, sort_order
FROM tasks
WHERE completed = 0
  AND reminder_at IS NOT NULL
  AND reminder_at != ''
  AND reminder_acknowledged = 0
  AND reminder_at <= ?
ORDER BY reminder_at ASC
)sql"));
    q.addBindValue(iso(nowUtc));
    if (!q.exec()) {
        m_lastError = q.lastError();
        return out;
    }
    while (q.next()) {
        Task t;
        t.id = q.value(0).toInt();
        t.title = q.value(1).toString();
        t.description = q.value(2).toString();
        t.priority = q.value(3).toInt();
        t.createdAt = fromIso(q.value(4).toString());
        t.updatedAt = fromIso(q.value(5).toString());
        t.dueDate = fromIso(q.value(6).toString());
        t.completed = q.value(7).toInt() != 0;
        t.completedAt = fromIso(q.value(8).toString());
        t.listName = q.value(9).toString();
        t.starred = q.value(10).toInt() != 0;
        t.reminderAt = fromIso(q.value(11).toString());
        t.reminderAcknowledged = q.value(12).toInt() != 0;
        t.sortOrder = q.value(13).toInt();
        out.push_back(std::move(t));
    }
    return out;
}

bool TaskDatabase::snoozeReminder(int taskId, const QDateTime &nextReminderUtc) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE tasks SET reminder_at = ?, reminder_acknowledged = 0, updated_at = ? WHERE id = ?"));
    q.addBindValue(iso(nextReminderUtc));
    q.addBindValue(iso(QDateTime::currentDateTimeUtc()));
    q.addBindValue(taskId);
    if (!q.exec()) {
        m_lastError = q.lastError();
        return false;
    }
    return true;
}

bool TaskDatabase::acknowledgeReminder(int taskId) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE tasks SET reminder_acknowledged = 1, updated_at = ? WHERE id = ?"));
    q.addBindValue(iso(QDateTime::currentDateTimeUtc()));
    q.addBindValue(taskId);
    if (!q.exec()) {
        m_lastError = q.lastError();
        return false;
    }
    return true;
}

bool TaskDatabase::beginFocusSession(int taskId, const QDateTime &startUtc, int *sessionId) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("INSERT INTO focus_sessions(task_id, start_time, end_time, duration_minutes) VALUES(?, ?, NULL, 0)"));
    if (taskId > 0) {
        q.addBindValue(taskId);
    } else {
        q.addBindValue(QVariant(QMetaType(QMetaType::Int)));
    }
    q.addBindValue(iso(startUtc));
    if (!q.exec()) {
        m_lastError = q.lastError();
        return false;
    }
    if (sessionId) {
        *sessionId = q.lastInsertId().toInt();
    }
    return true;
}

bool TaskDatabase::finishFocusSession(int sessionId, const QDateTime &endUtc, int durationMinutes) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("UPDATE focus_sessions SET end_time = ?, duration_minutes = ? WHERE id = ?"));
    q.addBindValue(iso(endUtc));
    q.addBindValue(qMax(0, durationMinutes));
    q.addBindValue(sessionId);
    if (!q.exec()) {
        m_lastError = q.lastError();
        return false;
    }
    return true;
}

int TaskDatabase::totalFocusMinutesForTask(int taskId) const {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT COALESCE(SUM(duration_minutes), 0) FROM focus_sessions WHERE task_id = ?"));
    q.addBindValue(taskId);
    if (!q.exec()) {
        m_lastError = q.lastError();
        return 0;
    }
    if (!q.next()) {
        return 0;
    }
    return q.value(0).toInt();
}

int TaskDatabase::totalFocusMinutes() const {
    QSqlQuery q(m_db);
    if (!q.exec(QStringLiteral("SELECT COALESCE(SUM(duration_minutes), 0) FROM focus_sessions"))) {
        m_lastError = q.lastError();
        return 0;
    }
    if (!q.next()) {
        return 0;
    }
    return q.value(0).toInt();
}

QList<TaskDatabase::FocusSessionLog> TaskDatabase::fetchRecentFocusSessions(int limit) const {
    QList<FocusSessionLog> out;
    if (!m_db.isOpen() || limit <= 0) {
        return out;
    }

    const int capped = qMin(limit, 100); // defensive cap

    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(R"sql(
        SELECT fs.id,
               fs.task_id,
               fs.start_time,
               fs.end_time,
               fs.duration_minutes,
               t.title
        FROM focus_sessions fs
        LEFT JOIN tasks t ON t.id = fs.task_id
        ORDER BY fs.start_time DESC
        LIMIT ?
    )sql"));
    q.addBindValue(capped);
    if (!q.exec()) {
        m_lastError = q.lastError();
        return out;
    }

    while (q.next()) {
        FocusSessionLog e;
        e.sessionId = q.value(0).toInt();
        e.taskId = q.value(1).toInt();
        e.startTimeUtc = fromIso(q.value(2).toString());
        e.endTimeUtc = fromIso(q.value(3).toString());
        e.durationMinutes = q.value(4).toInt();
        e.taskTitle = q.value(5).toString();
        out.push_back(std::move(e));
    }

    return out;
}

bool TaskDatabase::saveSyncCursor(const QString &cursorValue) {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral(R"sql(
INSERT INTO app_meta(k, v) VALUES('sync_cursor', ?)
ON CONFLICT(k) DO UPDATE SET v = excluded.v
)sql"));
    q.addBindValue(cursorValue);
    if (!q.exec()) {
        m_lastError = q.lastError();
        return false;
    }
    return true;
}

QString TaskDatabase::loadSyncCursor() const {
    QSqlQuery q(m_db);
    q.prepare(QStringLiteral("SELECT v FROM app_meta WHERE k = 'sync_cursor' LIMIT 1"));
    if (!q.exec()) {
        m_lastError = q.lastError();
        return {};
    }
    if (!q.next()) {
        return {};
    }
    return q.value(0).toString();
}

