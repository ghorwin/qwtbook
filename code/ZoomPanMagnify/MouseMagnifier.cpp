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

#include "MouseMagnifier.h"

#include <QWheelEvent>

#include <qwt_plot.h>
#include <qwt_scale_map.h>

MouseMagnifier::MouseMagnifier(QWidget * canvas) :
	QwtPlotMagnifier(canvas)
{
	// Vergrößern per Maustaste abschalten (rechte Maustaste gehört dem Zoomer)
	setMouseButton(Qt::NoButton);
	// Tasten +/- gehören ebenfalls dem Zoomer, daher Strg + Bild auf/ab verwenden
	setZoomInKey(Qt::Key_PageUp, Qt::ControlModifier);
	setZoomOutKey(Qt::Key_PageDown, Qt::ControlModifier);
	// Mausrad nach vorn = vergrößern (Standard ist umgekehrt, Faktor 0.9)
	setWheelFactor(1/0.9);
}


void MouseMagnifier::widgetWheelEvent(QWheelEvent * wheelEvent) {
#if QT_VERSION >= QT_VERSION_CHECK(5,14,0)
	m_mousePos = wheelEvent->position().toPoint();
#else
	m_mousePos = wheelEvent->pos();
#endif
	QwtPlotMagnifier::widgetWheelEvent(wheelEvent);
	m_mousePos = QPoint(-1,-1); // Tastatur nutzt wieder die Mitte
}


void MouseMagnifier::rescale(double factor) {
	QwtPlot * plt = plot();
	if (plt == nullptr || factor == 1.0 || factor <= 0.0)
		return;

	const bool autoReplot = plt->autoReplot();
	plt->setAutoReplot(false);

	for (int axisPos = 0; axisPos < QwtAxis::AxisPositions; ++axisPos) {
		const QwtAxisId axisId(axisPos);
		if (!isAxisEnabled(axisId))
			continue;

		const QwtScaleMap map = plt->canvasMap(axisId);
		// Rechnung in Pixelkoordinaten, dann funktioniert das auch bei logarithmischen Achsen
		const double p1 = map.p1();
		const double p2 = map.p2();
		double center = 0.5*(p1 + p2);
		if (m_mousePos.x() >= 0)
			center = QwtAxis::isXAxis(axisPos) ? m_mousePos.x() : m_mousePos.y();

		// Abstand der Skalenenden vom Fixpunkt skalieren
		const double v1 = map.invTransform(center + (p1 - center)*factor);
		const double v2 = map.invTransform(center + (p2 - center)*factor);
		plt->setAxisScale(axisId, v1, v2);
	}

	plt->setAutoReplot(autoReplot);
	plt->replot();
	emit rescaled();
}
