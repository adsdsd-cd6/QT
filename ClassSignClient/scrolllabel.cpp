#include "scrolllabel.h"
#include <QPainter>
#include <QFontMetrics>

ScrollLabel::ScrollLabel(QWidget *parent)
    : QLabel(parent)
    , m_scrollTimer(new QTimer(this))
    , m_switchTimer(new QTimer(this))
{
    setMinimumHeight(30);
    setStyleSheet("background-color: #007ACC; border-radius: 5px; color: white;");

    connect(m_scrollTimer, &QTimer::timeout, this, &ScrollLabel::updateScroll);
    connect(m_switchTimer, &QTimer::timeout, this, &ScrollLabel::switchToNextNotice);

    m_scrollTimer->start(50);   // 滚动速度：2像素/50ms
    m_switchTimer->start(10000); // 每10秒切换公告

    // 设置默认公告（防止上层传空）
    setNotices({
        "【系统】正在加载公告...",
        "【提示】请稍候。",
        "【班牌】初始化中..."
    });
}

void ScrollLabel::setNotices(const QVector<QString>& notices)
{
    if (notices.isEmpty()) return;

    m_notices = notices;
    m_currentIndex = 0;
    m_currentText = m_notices[0];
    m_offset = width(); // 从右侧进入
    update();
}

void ScrollLabel::paintEvent(QPaintEvent *e)
{
    Q_UNUSED(e);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::white);
    painter.setFont(QFont("Microsoft YaHei", 12, QFont::Bold));

    int textWidth = painter.fontMetrics().horizontalAdvance(m_currentText);
    painter.drawText(m_offset, height() / 2 + 5, m_currentText);

    if (m_offset < -textWidth) {
        m_offset = width();
    }
}

void ScrollLabel::updateScroll()//djhakazsxlj
{
    m_offset -= 2;
    update();
}

void ScrollLabel::switchToNextNotice()
{
    if (m_notices.size() > 1) {
        m_currentIndex = (m_currentIndex + 1) % m_notices.size();
        m_currentText = m_notices[m_currentIndex];
        m_offset = width(); // 重置滚动位置
        update();
    }
}
