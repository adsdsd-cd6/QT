#include "dbmanager.h"
#include <QSqlError>
#include <QDateTime>
#include <QDebug>
#include <QSqlQuery>

DbManager* DbManager::getInstance()
{
    static DbManager instance;
    return &instance;
}

DbManager::DbManager(QObject *parent) : QObject(parent)
{
    init();
}

DbManager::~DbManager()
{
    if (m_db.isOpen()) {
        m_db.close();
    }
}

bool DbManager::init()
{
    m_db = QSqlDatabase::addDatabase("QSQLITE");
    m_db.setDatabaseName("class_sign.db");

    if (!m_db.open()) {
        qWarning() << "Failed to open database:" << m_db.lastError().text();
        return false;
    }

    return createTables();//hdjagsjdhao
}

bool DbManager::createTables()
{
    QSqlQuery query(m_db);

    // 课表表
    query.exec("CREATE TABLE IF NOT EXISTS schedule ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "class_time TEXT, "
               "course TEXT, "
               "teacher TEXT, "
               "classroom TEXT)");

    // 公告表
    query.exec("CREATE TABLE IF NOT EXISTS notice ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT, "
               "content TEXT NOT NULL, "
               "timestamp DATETIME DEFAULT CURRENT_TIMESTAMP)");

    // ✅ 关键：如果公告表为空，插入 3 条默认公告
    query.exec("SELECT COUNT(*) FROM notice");
    if (query.next() && query.value(0).toInt() == 0) {
        QStringList defaults = {
            "【重要通知】本周五下午全校大扫除，请各班认真打扫！",
            "【教务提醒】期中考试安排已发布，请登录教务系统查看。",
            "【温馨提醒】天气转凉，请同学们注意添衣保暖，预防感冒。"
        };

        QSqlQuery insertQuery(m_db);
        insertQuery.prepare("INSERT INTO notice (content) VALUES (?)");
        for (const QString& msg : defaults) {
            insertQuery.addBindValue(msg);
            insertQuery.exec();
        }
        qDebug() << "✅ Initialized with 3 default notices.";
    }

    return true;
}

void DbManager::cacheSchedule(const QVariant& scheduleData)
{
    QSqlQuery query(m_db);
    m_db.transaction();
    query.exec("DELETE FROM schedule");

    query.prepare("INSERT INTO schedule (class_time, course, teacher, classroom) "
                  "VALUES (?, ?, ?, ?)");

    for (const auto& item : scheduleData.toList()) {
        auto map = item.toMap();
        query.addBindValue(map["time"].toString());
        query.addBindValue(map["course"].toString());
        query.addBindValue(map["teacher"].toString());
        query.addBindValue(map["classroom"].toString());
        query.exec();
    }
    m_db.commit();
}

QVariantList DbManager::getAllSchedule()
{
    QVariantList result;
    QSqlQuery query(m_db);
    if (query.exec("SELECT classroom, class_time, course, teacher FROM schedule ORDER BY class_time")) {
        while (query.next()) {
            QVariantMap row;
            row["classroom"] = query.value(0).toString();
            row["class_time"] = query.value(1).toString();
            row["course"] = query.value(2).toString();
            row["teacher"] = query.value(3).toString();
            result.append(row);
        }
    }
    return result;
}

QVariantList DbManager::getCurrentSchedule()
{
    return getAllSchedule();
}

void DbManager::cacheNotice(const QString& content)
{
    QSqlQuery query(m_db);
    query.prepare("INSERT INTO notice (content) VALUES (?)");
    query.addBindValue(content);
    query.exec();

    // 保留最近 5 条
    query.exec("DELETE FROM notice WHERE id NOT IN ("
               "SELECT id FROM notice ORDER BY timestamp DESC LIMIT 5)");
}

QVector<QString> DbManager::getAllNotices()
{
    QVector<QString> notices;
    QSqlQuery query(m_db);
    if (query.exec("SELECT content FROM notice ORDER BY timestamp DESC")) {
        while (query.next()) {
            notices.append(query.value(0).toString());
        }
    }

    // 双重保险：即使数据库异常，也返回默认公告
    if (notices.isEmpty()) {
        notices = {
            "【系统】暂无公告",
            "【提示】正在同步服务器数据...",
            "【班牌】欢迎使用智能教室展示系统！"
        };
    }
    return notices;
}
