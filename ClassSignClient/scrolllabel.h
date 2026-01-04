#ifndef SCROLLLABEL_H
#define SCROLLLABEL_H

#include <QLabel>
#include <QTimer>
#include <QVector>

class ScrollLabel : public QLabel
{
    Q_OBJECT
public:
    explicit ScrollLabel(QWidget *parent = nullptr);
    void setNotices(const QVector<QString>& notices);

protected:
    void paintEvent(QPaintEvent *e) override;

private slots:
    void updateScroll();
    void switchToNextNotice();

private:
    QVector<QString> m_notices;
    int m_currentIndex = 0;
    QString m_currentText;
    int m_offset = 0;
    QTimer* m_scrollTimer;
    QTimer* m_switchTimer; // 10秒切换
};

#endif // SCROLLLABEL_H
