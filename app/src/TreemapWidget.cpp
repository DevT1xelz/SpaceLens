#include "TreemapWidget.h"

#include <QColor>
#include <QFont>
#include <QPainter>
#include <QPaintEvent>
#include <QFontMetrics>
#include <algorithm>
#include <numeric>
#include <utility>

namespace {

QString readableSize(quint64 bytes) {
    const double value = static_cast<double>(bytes);
    if (bytes >= 1024ULL * 1024ULL * 1024ULL * 1024ULL)
        return QString::number(value / (1024.0 * 1024.0 * 1024.0 * 1024.0), 'f', 1) + " TB";
    if (bytes >= 1024ULL * 1024ULL * 1024ULL)
        return QString::number(value / (1024.0 * 1024.0 * 1024.0), 'f', 1) + " GB";
    if (bytes >= 1024ULL * 1024ULL)
        return QString::number(value / (1024.0 * 1024.0), 'f', 1) + " MB";
    if (bytes >= 1024ULL)
        return QString::number(value / 1024.0, 'f', 1) + " KB";
    return QString::number(bytes) + " B";
}

QColor tileColor(int index) {
    const QVector<QColor> colors = {
        QColor("#6549D5"), QColor("#3869C8"), QColor("#168C91"), QColor("#8860C9"),
        QColor("#3D7DAD"), QColor("#4C5FA8"), QColor("#287B71"), QColor("#7654A8"),
        QColor("#536F98"), QColor("#337F9B"), QColor("#6050A1"), QColor("#477C8A")
    };
    return colors.at(index % colors.size());
}

}

TreemapWidget::TreemapWidget(QWidget *parent) : QWidget(parent) {
    setMinimumHeight(300);
    setMouseTracking(true);
}

void TreemapWidget::setItems(QVector<SpaceItem> items) {
    std::sort(items.begin(), items.end(), [](const SpaceItem &a, const SpaceItem &b) {
        return a.size > b.size;
    });
    if (items.size() > 36)
        items.resize(36);
    items_ = std::move(items);
    update();
}

void TreemapWidget::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), QColor("#11131A"));

    if (items_.isEmpty()) {
        painter.setPen(QColor("#737B8E"));
        painter.setFont(QFont("Inter", 11));
        painter.drawText(rect(), Qt::AlignCenter, "Choose a folder to explore disk usage");
        return;
    }

    QRectF area = QRectF(rect()).adjusted(4, 4, -4, -4);
    const quint64 total = std::accumulate(items_.cbegin(), items_.cend(), quint64(0), [](quint64 value, const SpaceItem &item) {
        return value + item.size;
    });
    if (total == 0) {
        painter.setPen(QColor("#737B8E"));
        painter.drawText(rect(), Qt::AlignCenter, "No measurable file sizes in this location");
        return;
    }
    drawRange(painter, area, 0, items_.size());
}

void TreemapWidget::drawRange(QPainter &painter, const QRectF &rect, int first, int last) {
    if (first >= last || rect.width() < 2 || rect.height() < 2)
        return;

    if (last - first == 1) {
        const SpaceItem &item = items_.at(first);
        const QRectF tile = rect.adjusted(2, 2, -2, -2);
        painter.setPen(QPen(QColor("#171923"), 2));
        painter.setBrush(tileColor(first));
        painter.drawRoundedRect(tile, 7, 7);
        painter.setPen(QColor("#FFFFFF"));
        const int textWidth = qMax(0, static_cast<int>(tile.width()) - 22);
        if (tile.width() > 92 && tile.height() > 42) {
            QFont titleFont("Inter", 10, QFont::DemiBold);
            painter.setFont(titleFont);
            painter.drawText(tile.adjusted(11, 9, -8, -tile.height() / 2), Qt::AlignLeft | Qt::AlignVCenter,
                             QFontMetrics(titleFont).elidedText(item.name, Qt::ElideRight, textWidth));
            QFont detailFont("Inter", 9);
            painter.setFont(detailFont);
            painter.setPen(QColor(255, 255, 255, 190));
            painter.drawText(tile.adjusted(11, tile.height() / 2 - 2, -8, -7), Qt::AlignLeft | Qt::AlignVCenter,
                             readableSize(item.size));
        } else if (tile.width() > 54 && tile.height() > 25) {
            QFont detailFont("Inter", 8, QFont::DemiBold);
            painter.setFont(detailFont);
            painter.drawText(tile.adjusted(7, 3, -5, -3), Qt::AlignLeft | Qt::AlignVCenter,
                             QFontMetrics(detailFont).elidedText(item.name, Qt::ElideRight, textWidth));
        }
        return;
    }

    quint64 sum = 0;
    for (int index = first; index < last; ++index)
        sum += items_.at(index).size;

    const quint64 half = sum / 2;
    quint64 accumulated = 0;
    int split = first + 1;
    for (int index = first; index < last - 1; ++index) {
        accumulated += items_.at(index).size;
        split = index + 1;
        if (accumulated >= half)
            break;
    }

    const quint64 firstSum = std::accumulate(items_.cbegin() + first, items_.cbegin() + split, quint64(0), [](quint64 value, const SpaceItem &item) {
        return value + item.size;
    });
    const double ratio = qBound(0.12, static_cast<double>(firstSum) / static_cast<double>(sum == 0 ? 1 : sum), 0.88);

    if (rect.width() >= rect.height()) {
        const double width = rect.width() * ratio;
        drawRange(painter, QRectF(rect.left(), rect.top(), width, rect.height()), first, split);
        drawRange(painter, QRectF(rect.left() + width, rect.top(), rect.width() - width, rect.height()), split, last);
    } else {
        const double height = rect.height() * ratio;
        drawRange(painter, QRectF(rect.left(), rect.top(), rect.width(), height), first, split);
        drawRange(painter, QRectF(rect.left(), rect.top() + height, rect.width(), rect.height() - height), split, last);
    }
}
