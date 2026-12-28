/*

The MIT License (MIT)

Copyright (c) 2026 Andreas Nicolai

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.

*/

#include "Zoomer.h"

#include <QStack>
#include <QRectF>
#include <QPointF>
#include <QBrush>

#include <qwt_text.h>

Zoomer::Zoomer(QwtAxisId xAxis, QwtAxisId yAxis, QWidget * canvas) :
	QwtPlotZoomer(xAxis, yAxis, canvas)
{
	// Rechte Maustaste: eine Stufe zurück
	setMousePattern(QwtEventPattern::MouseSelect3, Qt::RightButton);
	// Strg + rechte Maustaste: zurück zur Zoom-Basis
	setMousePattern(QwtEventPattern::MouseSelect2, Qt::RightButton, Qt::ControlModifier);
	// Umschalt + rechte Maustaste: eine Stufe vor
	setMousePattern(QwtEventPattern::MouseSelect6, Qt::RightButton, Qt::ShiftModifier);
}


void Zoomer::syncWithScales() {
	const QRectF rect = scaleRect(); // aktuell sichtbarer Ausschnitt
	if (rect == zoomRect())
		return; // nichts zu tun

	QStack<QRectF> stack = zoomStack();
	int idx = (int)zoomRectIndex();
	if (idx == 0) {
		// Die Zoom-Basis soll erhalten bleiben, daher neuen Eintrag anlegen.
		// Einträge oberhalb der aktuellen Position werden verworfen (wie bei zoom()).
		stack.resize(1);
		stack.push(rect);
		idx = 1;
	}
	else {
		stack[idx] = rect; // aktuellen Eintrag ersetzen
	}
	setZoomStack(stack, idx);
}


QwtText Zoomer::trackerTextF(const QPointF & pos) const {
	QString text = QString("%1 %2\n%3 %4")
			.arg(pos.x(), 0, 'f', 1).arg(m_xUnit)
			.arg(pos.y(), 0, 'f', 2).arg(m_yUnit);
	QwtText t(text);
	// halbtransparenter Hintergrund, damit der Text über Kurven lesbar bleibt
	t.setBackgroundBrush(QBrush(QColor(255,255,255,200)));
	return t;
}
