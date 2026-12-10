#pragma once

#include <QWidget>
#include <QRectF>
#include <QVector>
#include <QString>
#include <QtGlobal>

class QPainter;

struct SpaceItem {
    QString name;
    QString path;
    quint64 size = 0;
};

class TreemapWidget final : public QWidget {
public:
    explicit TreemapWidget(QWidget *parent = nullptr);
    void setItems(QVector<SpaceItem> items);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void drawRange(QPainter &painter, const QRectF &rect, int first, int last);
    QVector<SpaceItem> items_;
};
