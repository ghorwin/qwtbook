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

#ifndef PLOT_H
#define PLOT_H

#include <qwt_plot.h>

class QwtPlotCurve;
class QwtPlotPanner;
class Zoomer;
class MouseMagnifier;

class Plot : public QwtPlot {
	Q_OBJECT
public:
	Plot(QWidget * parent = nullptr);

public slots:
	/*! Erzeugt neue Messdaten für die angegebene Anzahl an Tagen und zeigt alles an. */
	void generateData(int days);
	/*! Schaltet die automatische Achsenskalierung wieder ein und setzt die Zoom-Basis neu. */
	void showAll();
	/*! Eine Zoomstufe zurück. */
	void zoomBack();
	/*! Eine Zoomstufe vor. */
	void zoomForward();

private slots:
	/*! Gleicht den Zoom-Stack beider Zoomer an die aktuellen Achsenskalen an. */
	void syncZoomers();

private:
	QwtPlotCurve	*m_temperature = nullptr;
	QwtPlotCurve	*m_humidity = nullptr;

	Zoomer			*m_zoomer = nullptr;	// xBottom + yLeft, mit Gummiband und Koordinatenanzeige
	Zoomer			*m_zoomerRight = nullptr;	// xBottom + yRight, unsichtbar
	QwtPlotPanner	*m_panner = nullptr;
	MouseMagnifier	*m_magnifier = nullptr;
};

#endif // PLOT_H
