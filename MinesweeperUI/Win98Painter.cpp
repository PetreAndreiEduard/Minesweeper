#include "Win98Painter.h"

#include <QFont>
#include <QPainter>
#include <QPen>
#include <QPolygon>
#include <QPolygonF>
#include <QString>
#include <algorithm>

namespace Win98 {

    namespace {

        const QColor kSegmentOn(255, 0, 0);
        const QColor kSegmentOff(64, 0, 0);

        constexpr int kDigitMasks[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
        constexpr int kMinusMask = 0x40;
        constexpr int kDigitWidth = 13;

        QColor numberColor(int n) {
            switch (n) {
            case 1: return QColor(0, 0, 255);
            case 2: return QColor(0, 128, 0);
            case 3: return QColor(255, 0, 0);
            case 4: return QColor(0, 0, 128);
            case 5: return QColor(128, 0, 0);
            case 6: return QColor(0, 128, 128);
            case 7: return QColor(0, 0, 0);
            default: return QColor(128, 128, 128);
            }
        }

        QPolygonF horizontalSegment(int x, int y, int w) {
            return QPolygonF({ QPointF(x, y + 1), QPointF(x + 1, y), QPointF(x + w - 1, y),
                               QPointF(x + w, y + 1), QPointF(x + w - 1, y + 2), QPointF(x + 1, y + 2) });
        }

        QPolygonF verticalSegment(int x, int y, int h) {
            return QPolygonF({ QPointF(x + 1, y), QPointF(x + 2, y + 1), QPointF(x + 2, y + h - 1),
                               QPointF(x + 1, y + h), QPointF(x, y + h - 1), QPointF(x, y + 1) });
        }

        void drawDigit(QPainter& p, int x, int y, int mask) {
            const QPolygonF segments[7] = {
                horizontalSegment(x + 2, y + 1, 9),
                verticalSegment(x + 10, y + 2, 9),
                verticalSegment(x + 10, y + 11, 9),
                horizontalSegment(x + 2, y + 19, 9),
                verticalSegment(x + 1, y + 11, 9),
                verticalSegment(x + 1, y + 2, 9),
                horizontalSegment(x + 2, y + 10, 9),
            };

            p.setPen(Qt::NoPen);
            for (int i = 0; i < 7; ++i) {
                p.setBrush((mask >> i) & 1 ? kSegmentOn : kSegmentOff);
                p.drawPolygon(segments[i]);
            }
        }

    }

    void drawBevel(QPainter& p, const QRect& r, int width, const QColor& topLeft, const QColor& bottomRight) {
        for (int i = 0; i < width; ++i) {
            p.fillRect(r.x(), r.y() + i, r.width() - i, 1, topLeft);
            p.fillRect(r.x() + i, r.y(), 1, r.height() - i, topLeft);
            p.fillRect(r.x() + i + 1, r.bottom() - i, r.width() - i - 1, 1, bottomRight);
            p.fillRect(r.right() - i, r.y() + i + 1, 1, r.height() - i - 1, bottomRight);
        }
    }

    void drawRaisedCell(QPainter& p, int x, int y, int size) {
        p.fillRect(x, y, size, size, kFace);
        drawBevel(p, QRect(x, y, size, size), 2, kLight, kShadow);
    }

    void drawOpenCell(QPainter& p, int x, int y, int size, const QColor& background) {
        p.fillRect(x, y, size, size, background);
        p.fillRect(x, y, size, 1, kShadow);
        p.fillRect(x, y, 1, size, kShadow);
    }

    void drawMine(QPainter& p, int x, int y) {
        p.save();
        p.setRenderHint(QPainter::Antialiasing, false);
        p.fillRect(x + 2, y + 8, 13, 1, Qt::black);
        p.fillRect(x + 8, y + 2, 1, 13, Qt::black);
        p.fillRect(x + 4, y + 4, 1, 1, Qt::black);
        p.fillRect(x + 12, y + 4, 1, 1, Qt::black);
        p.fillRect(x + 4, y + 12, 1, 1, Qt::black);
        p.fillRect(x + 12, y + 12, 1, 1, Qt::black);
        p.setPen(Qt::NoPen);
        p.setBrush(Qt::black);
        p.drawEllipse(QRect(x + 4, y + 4, 9, 9));
        p.fillRect(x + 6, y + 6, 2, 2, Qt::white);
        p.restore();
    }

    void drawFlag(QPainter& p, int x, int y) {
        p.save();
        p.setRenderHint(QPainter::Antialiasing, false);
        p.setPen(Qt::NoPen);
        p.setBrush(Qt::red);
        p.drawPolygon(QPolygon({ QPoint(x + 8, y + 3), QPoint(x + 8, y + 8), QPoint(x + 3, y + 5) }));
        p.fillRect(x + 8, y + 3, 1, 8, Qt::black);
        p.fillRect(x + 6, y + 10, 5, 1, Qt::black);
        p.fillRect(x + 4, y + 11, 9, 2, Qt::black);
        p.restore();
    }

    void drawCross(QPainter& p, int x, int y) {
        p.save();
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(QPen(Qt::red, 1.5));
        p.drawLine(QPointF(x + 3, y + 3), QPointF(x + 13, y + 13));
        p.drawLine(QPointF(x + 13, y + 3), QPointF(x + 3, y + 13));
        p.restore();
    }

    void drawNumber(QPainter& p, int x, int y, int size, int number) {
        QFont font("Arial");
        font.setBold(true);
        font.setPixelSize(13);

        p.save();
        p.setFont(font);
        p.setPen(numberColor(number));
        p.drawText(QRect(x + 1, y + 1, size - 1, size - 1), Qt::AlignCenter, QString::number(number));
        p.restore();
    }

    void drawCounter(QPainter& p, const QRect& rect, int value) {
        drawBevel(p, rect, 1, kShadow, kLight);
        p.fillRect(rect.adjusted(1, 1, -1, -1), Qt::black);

        value = std::clamp(value, -99, 999);
        int masks[3];
        if (value < 0) {
            const int v = -value;
            masks[0] = kMinusMask;
            masks[1] = kDigitMasks[v / 10];
            masks[2] = kDigitMasks[v % 10];
        }
        else {
            masks[0] = kDigitMasks[value / 100];
            masks[1] = kDigitMasks[(value / 10) % 10];
            masks[2] = kDigitMasks[value % 10];
        }

        p.save();
        p.setRenderHint(QPainter::Antialiasing, false);
        for (int i = 0; i < 3; ++i)
            drawDigit(p, rect.x() + 1 + i * kDigitWidth, rect.y() + 1, masks[i]);
        p.restore();
    }

    void drawFace(QPainter& p, const QRect& rect, Face face, bool pressed) {
        p.fillRect(rect, kFace);
        drawBevel(p, rect, 1, kShadow, kShadow);
        if (pressed) {
            drawBevel(p, rect.adjusted(1, 1, -1, -1), 1, kShadow, kFace);
        }
        else {
            drawBevel(p, rect.adjusted(1, 1, -1, -1), 2, kLight, kShadow);
        }

        const qreal offset = pressed ? 1.0 : 0.0;
        const qreal cx = rect.x() + rect.width() / 2.0 + offset;
        const qreal cy = rect.y() + rect.height() / 2.0 + offset;

        p.save();
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(QPen(Qt::black, 1.0));
        p.setBrush(Qt::yellow);
        p.drawEllipse(QPointF(cx, cy), 8.5, 8.5);
        p.setBrush(Qt::NoBrush);

        auto drawEyes = [&]() {
            p.fillRect(QRectF(cx - 4, cy - 4, 2, 2), Qt::black);
            p.fillRect(QRectF(cx + 2, cy - 4, 2, 2), Qt::black);
            };

        auto drawSmile = [&]() {
            p.drawArc(QRectF(cx - 4.5, cy - 4.0, 9.0, 9.0), 210 * 16, 120 * 16);
            };

        switch (face) {
        case Face::Smile:
            drawEyes();
            drawSmile();
            break;
        case Face::Surprised:
            drawEyes();
            p.drawEllipse(QPointF(cx, cy + 3.0), 2.0, 2.0);
            break;
        case Face::Cool:
            p.fillRect(QRectF(cx - 7, cy - 4, 14, 1), Qt::black);
            p.setBrush(Qt::black);
            p.drawEllipse(QRectF(cx - 6, cy - 4, 5, 3.5));
            p.drawEllipse(QRectF(cx + 1, cy - 4, 5, 3.5));
            p.setBrush(Qt::NoBrush);
            drawSmile();
            break;
        case Face::Dead:
            p.drawLine(QPointF(cx - 5, cy - 5), QPointF(cx - 2, cy - 2));
            p.drawLine(QPointF(cx - 2, cy - 5), QPointF(cx - 5, cy - 2));
            p.drawLine(QPointF(cx + 2, cy - 5), QPointF(cx + 5, cy - 2));
            p.drawLine(QPointF(cx + 5, cy - 5), QPointF(cx + 2, cy - 2));
            p.drawArc(QRectF(cx - 4.0, cy + 2.0, 8.0, 7.0), 30 * 16, 120 * 16);
            break;
        }
        p.restore();
    }

}