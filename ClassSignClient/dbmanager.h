#ifndef DBMANAGER_H
#define DBMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QVariant>
#include <QVector>
#include <QString>

class DbManager : public QObject
{
    Q_OBJECT
public:
    static DbManager* getInstance();
    bool init();

    // 课表
    void cacheSchedule(const QVariant& scheduleData);
    QVariantList getAllSchedule();
    QVariantList getCurrentSchedule();

    // 公告：返回按时间倒序的公告列表（最新在前）
    void cacheNotice(const QString& content);
    QVector<QString> getAllNotices(); // 👈 返回多条

private:
    explicit DbManager(QObject *parent = nullptr);
    ~DbManager();

    bool createTables();
    QSqlDatabase m_db;
};

#endif // DBMANAGER_H
