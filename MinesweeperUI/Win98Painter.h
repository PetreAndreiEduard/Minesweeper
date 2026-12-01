#pragma once

#include <QColor>
#include <QRect>

class QPainter;

namespace Win98 {

	enum class Face { Smile, Surprised, Cool, Dead };

	inline const QColor kFace(192, 192, 192);
	inline const QColor kLight(255, 255, 255);
	inline const QColor kShadow(128, 128, 128);

	void drawBevel(QPainter& p, const QRect& r, int width, const QColor& topLeft, const QColor& bottomRight);
	void drawRaisedCell(QPainter& p, int x, int y, int size);
	void drawOpenCell(QPainter& p, int x, int y, int size, const QColor& background);
	void drawMine(QPainter& p, int x, int y);
	void drawFlag(QPainter& p, int x, int y);
	void drawCross(QPainter& p, int x, int y);
	void drawNumber(QPainter& p, int x, int y, int size, int number);
	void drawCounter(QPainter& p, const QRect& rect, int value);
	void drawFace(QPainter& p, const QRect& rect, Face face, bool pressed);

}