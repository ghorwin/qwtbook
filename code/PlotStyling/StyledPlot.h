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

#ifndef STYLEDPLOT_H
#define STYLEDPLOT_H

#include <QColor>

#include <qwt_plot.h>

/*! Ein QwtPlot, bei dem auch die Zeichenelemente (Kurven, Gitter, Markierungen)
	über ein Stylesheet angepasst werden können.

	Zeichenelemente sind keine Widgets und damit für Stylesheets unsichtbar. Daher
	stellt diese Klasse deren Eigenschaften als Qt-Properties bereit, welche im
	Stylesheet mit "qproperty-<name>" gesetzt werden.

	Nicht gesetzte Properties lassen die Zeichenelemente unverändert.
*/
class StyledPlot : public QwtPlot {
	Q_OBJECT
	Q_PROPERTY(QColor gridMajorColor READ gridMajorColor WRITE setGridMajorColor)
	Q_PROPERTY(QColor gridMinorColor READ gridMinorColor WRITE setGridMinorColor)
	Q_PROPERTY(QColor markerColor READ markerColor WRITE setMarkerColor)
	Q_PROPERTY(QColor pickerColor READ pickerColor WRITE setPickerColor)
	Q_PROPERTY(QString curveColors READ curveColors WRITE setCurveColors)
	Q_PROPERTY(double curveWidth READ curveWidth WRITE setCurveWidth)
	Q_PROPERTY(int axisTitleSize READ axisTitleSize WRITE setAxisTitleSize)
public:
	explicit StyledPlot(QWidget * parent = nullptr);

	QColor gridMajorColor() const { return m_gridMajorColor; }
	QColor gridMinorColor() const { return m_gridMinorColor; }
	QColor markerColor() const { return m_markerColor; }
	QColor pickerColor() const { return m_pickerColor; }
	QString curveColors() const { return m_curveColors; }
	double curveWidth() const { return m_curveWidth; }
	int axisTitleSize() const { return m_axisTitleSize; }

	void setGridMajorColor(const QColor & c)	{ m_gridMajorColor = c; applyItemStyle(); }
	void setGridMinorColor(const QColor & c)	{ m_gridMinorColor = c; applyItemStyle(); }
	void setMarkerColor(const QColor & c)		{ m_markerColor = c; applyItemStyle(); }
	void setPickerColor(const QColor & c)		{ m_pickerColor = c; applyItemStyle(); }
	/*! Liste mit Farben, getrennt durch Leerzeichen, z.B. "#1f77b4 #d62728". */
	void setCurveColors(const QString & colors)	{ m_curveColors = colors; applyItemStyle(); }
	void setCurveWidth(double width)			{ m_curveWidth = width; applyItemStyle(); }
	/*! Schriftgröße der Achsentitel in Punkt. */
	void setAxisTitleSize(int pointSize)		{ m_axisTitleSize = pointSize; applyItemStyle(); }

protected:
	/*! Zeichnet das Diagramm nach einem Wechsel des Stylesheets neu. */
	void changeEvent(QEvent * event) override;

private:
	/*! Überträgt alle gesetzten Properties auf die Zeichenelemente. */
	void applyItemStyle();

	QColor	m_gridMajorColor;
	QColor	m_gridMinorColor;
	QColor	m_markerColor;
	QColor	m_pickerColor;
	QString	m_curveColors;
	double	m_curveWidth = -1;
	int		m_axisTitleSize = -1;
};

#endif // STYLEDPLOT_H
