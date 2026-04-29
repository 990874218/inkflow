#pragma once

#include <QWidget>

class QLabel;

class DateHeader final : public QWidget {
    Q_OBJECT

public:
    explicit DateHeader(QWidget *parent = nullptr);

    void setCounts(int total, int pending, int completed);

private:
    void refreshDateText();

    QLabel *m_dateBig = nullptr;
    QLabel *m_subLine = nullptr;
    QLabel *m_stats = nullptr;
};

