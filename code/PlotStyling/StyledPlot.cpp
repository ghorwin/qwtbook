/*

The MIT License (MIT)

Copyright (c) 2025 Andreas Nicolai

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

#include "StyledPlot.h"

#include <QEvent>
#include <QPen>
#include <QStringList>

#include <qwt_picker.h>
#include <qwt_plot_curve.h>
#include <qwt_plot_grid.h>
#include <qwt_plot_marker.h>
#include <qwt_text.h>

StyledPlot::StyledPlot(QWidget * parent) :
	QwtPlot(parent)
{
	// auch nachträglich hinzugefügte Zeichenelemente sollen das Styling erhalten
	connect(this, &QwtPlot::itemAttached, this, [this](QwtPlotItem *, bool on) {
		if (on)
			applyItemStyle();
	});
}


void StyledPlot::changeEvent(QEvent * event) {
	QwtPlot::changeEvent(event);
	if (event->type() == QEvent::StyleChange)
		replot();
}


void StyledPlot::applyItemStyle() {
	// Gitter: nur die Farbe ändern, Linienart und -stärke bleiben erhalten
	for (QwtPlotItem * item : itemList(QwtPlotItem::Rtti_PlotGrid)) {
		QwtPlotGrid * grid = static_cast<QwtPlotGrid *>(item);
		QPen majorPen = grid->majorPen();
		QPen minorPen = grid->minorPen();
		if (m_gridMajorColor.isValid())
			majorPen.setColor(m_gridMajorColor);
		if (m_gridMinorColor.isValid())
			minorPen.setColor(m_gridMinorColor);
		grid->setMajorPen(majorPen);
		grid->setMinorPen(minorPen);
	}

	// Kurven: Farben der Reihe nach vergeben
	const QStringList colors = m_curveColors.split(' ');
	int index = 0;
	for (QwtPlotItem * item : itemList(QwtPlotItem::Rtti_PlotCurve)) {
		QwtPlotCurve * curve = static_cast<QwtPlotCurve *>(item);
		QPen pen = curve->pen();
		const QColor color(colors[index++ % colors.count()]);
		if (color.isValid())
			pen.setColor(color);
		if (m_curveWidth >= 0)
			pen.setWidthF(m_curveWidth);
		curve->setPen(pen);
	}

	// Markierungen: Linie und Beschriftung
	if (m_markerColor.isValid()) {
		for (QwtPlotItem * item : itemList(QwtPlotItem::Rtti_PlotMarker)) {
			QwtPlotMarker * marker = static_cast<QwtPlotMarker *>(item);
			QPen pen = marker->linePen();
			pen.setColor(m_markerColor);
			marker->setLinePen(pen);
			QwtText label = marker->label();
			label.setColor(m_markerColor);
			marker->setLabel(label);
		}
	}

	// Zoomer und Picker sind Kindobjekte der Zeichenfläche
	if (m_pickerColor.isValid() && canvas() != nullptr) {
		for (QwtPicker * picker : canvas()->findChildren<QwtPicker *>()) {
			picker->setRubberBandPen(m_pickerColor);
			picker->setTrackerPen(m_pickerColor);
		}
	}

	// Achsentitel: haben einen eigenen Font, der vom Stylesheet nicht erreicht wird
	if (m_axisTitleSize > 0) {
		for (int axis = 0; axis < QwtAxis::AxisPositions; ++axis) {
			QwtText title = axisTitle(axis);
			QFont font = title.font();
			font.setPointSize(m_axisTitleSize);
			font.setBold(true);
			title.setFont(font);
			setAxisTitle(axis, title);
		}
	}
}
