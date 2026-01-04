#ifndef SIGNWIDGET_H
#define SIGNWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QTableView>

class SyncWorker;
class ScrollLabel;

class SignWidget : public QWidget
{
    Q_OBJECT

public:
    explicit SignWidget(QWidget *parent = nullptr);
    ~SignWidget();

private slots:
    void updateDateTime();
    void refreshSchedule();

private:
    void setupUI();
    void loadInitialData();

    QLabel* m_timeLabel = nullptr;
    ScrollLabel* m_scrollLabel = nullptr;
    QLabel* m_currentCourseLabel = nullptr;
    QLabel* m_nextCourseLabel = nullptr;
    QTableView* m_scheduleTableView = nullptr;
    SyncWorker* m_syncWorker = nullptr;
};

#endif // SIGNWIDGET_H
