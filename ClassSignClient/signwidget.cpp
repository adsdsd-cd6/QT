#include "signwidget.h"
#include "dbmanager.h"
#include "syncworker.h"
#include "scrolllabel.h"

#include <QVBoxLayout>
#include <QLabel>
#include <QTimer>
#include <QDateTime>
#include <QHeaderView>
#include <QStandardItemModel>
#include <QFont>

SignWidget::SignWidget(QWidget *parent)
    : QWidget(parent)
    , m_syncWorker(new SyncWorker(this))
{
    setWindowTitle("教室班牌信息展示系统");
    resize(800, 600);
    setupUI();

    DbManager::getInstance()->init(); // 确保表和默认公告已创建
    loadInitialData();

    // 时间刷新
    QTimer* timeTimer = new QTimer(this);
    connect(timeTimer, &QTimer::timeout, this, &SignWidget::updateDateTime);
    timeTimer->start(1000);
    updateDateTime();

    // 网络同步
    connect(m_syncWorker, &SyncWorker::scheduleUpdated, this, &SignWidget::refreshSchedule);
    connect(m_syncWorker, &SyncWorker::noticeUpdated, this, [this]() {
        auto notices = DbManager::getInstance()->getAllNotices();
        m_scrollLabel->setNotices(notices);
    });

    QTimer::singleShot(1000, m_syncWorker, &SyncWorker::startSync);//dhsjahdajzk
}

SignWidget::~SignWidget() = default;

void SignWidget::setupUI()
{
    auto mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(15);

    m_timeLabel = new QLabel(this);
    m_timeLabel->setAlignment(Qt::AlignCenter);
    m_timeLabel->setFont(QFont("Microsoft YaHei", 18, QFont::Bold));
    mainLayout->addWidget(m_timeLabel);

    m_scrollLabel = new ScrollLabel(this);
    m_scrollLabel->setMinimumHeight(40);
    mainLayout->addWidget(m_scrollLabel);

    m_currentCourseLabel = new QLabel("当前无课程安排", this);
    m_currentCourseLabel->setFont(QFont("Microsoft YaHei", 14));
    m_currentCourseLabel->setStyleSheet("background-color: #ffdddd; padding: 8px; border-radius: 5px;");
    m_currentCourseLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(m_currentCourseLabel);

    m_nextCourseLabel = new QLabel("下一节：暂无", this);
    m_nextCourseLabel->setFont(QFont("Microsoft YaHei", 14));
    m_nextCourseLabel->setStyleSheet("background-color: #ddffdd; padding: 8px; border-radius: 5px;");
    m_nextCourseLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(m_nextCourseLabel);

    auto title = new QLabel("班级课表", this);
    title->setFont(QFont("Microsoft YaHei", 14, QFont::Bold));
    mainLayout->addWidget(title);

    m_scheduleTableView = new QTableView(this);
    m_scheduleTableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_scheduleTableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_scheduleTableView->setAlternatingRowColors(true);
    m_scheduleTableView->verticalHeader()->setVisible(false);
    m_scheduleTableView->horizontalHeader()->setStretchLastSection(true);
    mainLayout->addWidget(m_scheduleTableView);

    setLayout(mainLayout);
}

void SignWidget::loadInitialData()
{
    auto notices = DbManager::getInstance()->getAllNotices();
    m_scrollLabel->setNotices(notices);
    refreshSchedule();
}

void SignWidget::updateDateTime()
{
    m_timeLabel->setText(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
}

void SignWidget::refreshSchedule()
{
    auto list = DbManager::getInstance()->getAllSchedule();
    if (list.isEmpty()) {
        m_currentCourseLabel->setText("当前无课程安排");
        m_nextCourseLabel->setText("下一节：暂无");
        m_scheduleTableView->setModel(nullptr);
        return;
    }

    // 简化：取前两节
    auto first = list[0].toMap();
    QString current = QString("当前课程：<br>【%1】%2 - %3（%4）")
                          .arg(first["class_time"].toString())
                          .arg(first["course"].toString())
                          .arg(first["teacher"].toString())
                          .arg(first["classroom"].toString());
    m_currentCourseLabel->setText(current);

    if (list.size() >= 2) {
        auto second = list[1].toMap();
        QString next = QString("下一节课：<br>【%1】%2 - %3（%4）")
                           .arg(second["class_time"].toString())
                           .arg(second["course"].toString())
                           .arg(second["teacher"].toString())
                           .arg(second["classroom"].toString());
        m_nextCourseLabel->setText(next);
    }

    // 表格
    auto model = new QStandardItemModel(this);
    model->setHorizontalHeaderLabels({"教室", "时间", "课程", "教师"});
    for (const auto& item : list) {
        auto m = item.toMap();
        QList<QStandardItem*> row;
        row << new QStandardItem(m["classroom"].toString())
            << new QStandardItem(m["class_time"].toString())
            << new QStandardItem(m["course"].toString())
            << new QStandardItem(m["teacher"].toString());
        model->appendRow(row);
    }
    m_scheduleTableView->setModel(model);
    m_scheduleTableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
}
