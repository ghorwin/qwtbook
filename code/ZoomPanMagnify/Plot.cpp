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

#include "Plot.h"

#include <QtMath>
#include <QPen>

#include <qwt_plot_curve.h>
#include <qwt_plot_grid.h>
#include <qwt_plot_panner.h>
#include <qwt_legend.h>
#include <qwt_text.h>

#include "Zoomer.h"
#include "MouseMagnifier.h"

Plot::Plot(QWidget * parent) :
	QwtPlot(parent)
{
	setCanvasBackground(Qt::white);
	setAxisVisible(QwtAxis::YRight);
	setAxisTitle(QwtAxis::XBottom, "Zeit [h]");
	setAxisTitle(QwtAxis::YLeft, "Temperatur [°C]");
	setAxisTitle(QwtAxis::YRight, "Relative Luftfeuchte [%]");
	insertLegend(new QwtLegend, QwtPlot::BottomLegend);

	QwtPlotGrid * grid = new QwtPlotGrid;
	grid->setMajorPen(QColor(200,200,200), 0, Qt::DashLine);
	grid->attach(this);

	m_temperature = new QwtPlotCurve("Temperatur");
	m_temperature->setPen(QColor(180,40,20), 1.5);
	m_temperature->setRenderHint(QwtPlotItem::RenderAntialiased, true);
	m_temperature->attach(this);

	m_humidity = new QwtPlotCurve("Relative Luftfeuchte");
	m_humidity->setPen(QColor(20,80,180), 1.5);
	m_humidity->setRenderHint(QwtPlotItem::RenderAntialiased, true);
	m_humidity->setYAxis(QwtAxis::YRight);
	m_humidity->attach(this);

	// Daten zuerst setzen, dann die Zoomer erzeugen - so stimmt die Zoom-Basis gleich
	generateData(3);

	// Zoomer für die linke y-Achse, mit Gummiband und Koordinatenanzeige
	m_zoomer = new Zoomer(QwtAxis::XBottom, QwtAxis::YLeft, canvas());
	m_zoomer->m_xUnit = "h";
	m_zoomer->m_yUnit = "°C";
	m_zoomer->setRubberBandPen(QPen(QColor(180,40,20), 1, Qt::DashLine));
	m_zoomer->setTrackerMode(QwtPicker::AlwaysOn);

	// Zweiter Zoomer für die rechte y-Achse, ohne eigene Anzeige
	m_zoomerRight = new Zoomer(QwtAxis::XBottom, QwtAxis::YRight, canvas());
	m_zoomerRight->setRubberBand(QwtPicker::NoRubberBand);
	m_zoomerRight->setTrackerMode(QwtPicker::AlwaysOff);

	// Panner auf der mittleren Maustaste
	m_panner = new QwtPlotPanner(canvas());
	m_panner->setMouseButton(Qt::MiddleButton);
	connect(m_panner, &QwtPlotPanner::panned, this, &Plot::syncZoomers);

	// Mausrad vergrößert/verkleinert um die Mausposition
	m_magnifier = new MouseMagnifier(canvas());
	connect(m_magnifier, &MouseMagnifier::rescaled, this, &Plot::syncZoomers);
}


void Plot::generateData(int days) {
	QVector<double> t, temp, rh;
	const int n = days*24*4; // 15-Minuten-Werte
	for (int i=0; i<=n; ++i) {
		double h = i*0.25;
		double daily = qSin(2*M_PI*(h - 9)/24.);
		t.append(h);
		temp.append(20 + 6*daily + 0.8*qSin(h*1.7) + 0.3*qSin(h*7.3));
		rh.append(55 - 15*daily + 2*qSin(h*1.3 + 1));
	}
	m_temperature->setSamples(t, temp);
	m_humidity->setSamples(t, rh);
	showAll();
}


void Plot::showAll() {
	setAxisAutoScale(QwtAxis::XBottom);
	setAxisAutoScale(QwtAxis::YLeft);
	setAxisAutoScale(QwtAxis::YRight);
	// Im Konstruktor gibt es die Zoomer noch nicht
	if (m_zoomer == nullptr) {
		replot();
		return;
	}
	m_zoomer->setZoomBase(true);		// replot() + Skalen als neue Basis übernehmen
	m_zoomerRight->setZoomBase(false);	// replot() ist bereits erfolgt
}


void Plot::zoomBack() {
	m_zoomer->zoom(-1);
	m_zoomerRight->zoom(-1);
}


void Plot::zoomForward() {
	m_zoomer->zoom(+1);
	m_zoomerRight->zoom(+1);
}


void Plot::syncZoomers() {
	m_zoomer->syncWithScales();
	m_zoomerRight->syncWithScales();
}
