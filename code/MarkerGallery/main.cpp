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

#include <QApplication>
#include <QGridLayout>
#include <QLocale>
#include <QPainter>
#include <QTabWidget>

#include <cmath>

#include <QwtPlot>
#include <QwtPlotCurve>
#include <QwtPlotMarker>
#include <QwtSymbol>
#include <QwtText>

#include <qwt_painter.h>

// Marker, dessen Hilfslinien an den Achsen beginnen und am Markerpunkt enden
class DropLineMarker : public QwtPlotMarker {
protected:
	void drawLines(QPainter * painter, const QRectF & canvasRect, const QPointF & pos) const override {
		painter->setPen(linePen());
		QwtPainter::drawLine(painter, QPointF(canvasRect.left(), pos.y()), pos);
		QwtPainter::drawLine(painter, pos, QPointF(pos.x(), canvasRect.bottom()));
	}
};


// Temperaturverlauf: Heizung läuft 40 min, danach kühlt es wieder ab
double temperature(double t) {
	const double tOff = 40;
	if (t <= tOff)
		return 20 + 60*(1 - std::exp(-t/15));
	return 20 + (temperature(tOff) - 20)*std::exp(-(t - tOff)/20);
}


// Diagramm mit verschiedenen Markervarianten
QwtPlot * createVariantsPlot() {
	QwtPlot * plot = new QwtPlot;
	plot->setContentsMargins(8,8,8,8);
	plot->setCanvasBackground(Qt::white);
	plot->setAxisTitle(QwtPlot::xBottom, QwtText("Zeit [min]"));
	plot->setAxisTitle(QwtPlot::yLeft, QwtText("Temperatur [°C]"));
	plot->setAxisScale(QwtPlot::xBottom, 0, 100);
	plot->setAxisScale(QwtPlot::yLeft, 0, 100);

	QVector<double> x, y;
	for (int t = 0; t <= 100; ++t) {
		x.append(t);
		y.append(temperature(t));
	}
	QwtPlotCurve * curve = new QwtPlotCurve;
	curve->setPen(QColor(0,40,180), 2);
	curve->setRenderHint(QwtPlotItem::RenderAntialiased, true);
	curve->setSamples(x, y);
	curve->attach(plot);

	// 1. Horizontale Linie, Label rechts über der Linie
	QwtPlotMarker * limit = new QwtPlotMarker;
	limit->setLineStyle(QwtPlotMarker::HLine);
	limit->setLinePen(QColor(200,0,0), 2, Qt::DashLine);
	limit->setYValue(90);
	limit->setLabel(QwtText("Grenzwert 90 °C")); // Text wird in der Farbe der Linie gezeichnet
	limit->setLabelAlignment(Qt::AlignRight | Qt::AlignTop);
	limit->attach(plot);

	// 2. Vertikale Linie, gedrehtes Label unten rechts neben der Linie
	QwtPlotMarker * heatingOff = new QwtPlotMarker;
	heatingOff->setLineStyle(QwtPlotMarker::VLine);
	heatingOff->setLinePen(QColor(120,120,120), 1);
	heatingOff->setXValue(40);
	heatingOff->setLabel(QwtText("Heizung aus"));
	heatingOff->setLabelOrientation(Qt::Vertical);
	heatingOff->setLabelAlignment(Qt::AlignRight | Qt::AlignBottom);
	heatingOff->attach(plot);

	// 3. Symbol mit Label rechts oben
	QwtPlotMarker * maximum = new QwtPlotMarker;
	maximum->setValue(40, temperature(40));
	QwtSymbol * circle = new QwtSymbol(QwtSymbol::Ellipse);
	circle->setSize(9);
	circle->setPen(QColor(0,40,180), 2);
	circle->setBrush(Qt::white);
	maximum->setSymbol(circle); // Marker wird Besitzer des Symbols
	maximum->setLabel(QwtText("Maximum"));
	maximum->setLabelAlignment(Qt::AlignRight | Qt::AlignTop);
	maximum->setRenderHint(QwtPlotItem::RenderAntialiased, true);
	maximum->attach(plot);

	// 4. Anderes Symbol, Label zentriert darüber
	QwtPlotMarker * outlier = new QwtPlotMarker;
	outlier->setValue(12, 72);
	QwtSymbol * cross = new QwtSymbol(QwtSymbol::XCross);
	cross->setSize(9);
	cross->setPen(QColor(200,0,0), 2);
	outlier->setSymbol(cross);
	outlier->setLabel(QwtText("Ausreißer"));
	outlier->setLabelAlignment(Qt::AlignHCenter | Qt::AlignTop);
	outlier->setSpacing(4);
	outlier->attach(plot);

	// 5. Fadenkreuz mit hinterlegtem Label
	QwtPlotMarker * crosshair = new QwtPlotMarker;
	crosshair->setLineStyle(QwtPlotMarker::Cross);
	crosshair->setLinePen(QColor(0,130,60), 1, Qt::DotLine);
	crosshair->setValue(75, temperature(75));
	QwtText crosshairLabel(QString("75 min | %1 °C").arg(QLocale(QLocale::German).toString(temperature(75), 'f', 1)));
	crosshairLabel.setColor(Qt::white);
	crosshairLabel.setBackgroundBrush(QColor(0,130,60));
	crosshairLabel.setBorderRadius(3);
	crosshair->setLabel(crosshairLabel);
	crosshair->setLabelAlignment(Qt::AlignRight | Qt::AlignTop);
	crosshair->setSpacing(5);
	crosshair->attach(plot);

	// 6. Eigene Markerklasse, Hilfslinien nur bis zum Punkt
	const double tHalf = 40 + 20*std::log(2.0);
	DropLineMarker * halfLife = new DropLineMarker;
	halfLife->setLinePen(QColor(200,110,0), 1, Qt::DashLine);
	halfLife->setValue(tHalf, temperature(tHalf));
	QwtSymbol * diamond = new QwtSymbol(QwtSymbol::Diamond);
	diamond->setSize(10);
	diamond->setPen(QColor(200,110,0), 1);
	diamond->setBrush(QColor(255,190,80));
	halfLife->setSymbol(diamond);
	halfLife->setLabel(QwtText("halb abgekühlt"));
	halfLife->setLabelAlignment(Qt::AlignRight | Qt::AlignTop);
	halfLife->attach(plot);

	// 7. Nur Text, ohne Linie und Symbol
	QwtPlotMarker * note = new QwtPlotMarker;
	note->setValue(20, 10);
	QwtText noteLabel("<b>Aufheizphase</b><br>Heizleistung 100 %", QwtText::RichText);
	noteLabel.setBackgroundBrush(QColor(255,250,215));
	noteLabel.setBorderPen(QColor(200,190,140));
	note->setLabel(noteLabel); // Standardausrichtung ist Qt::AlignCenter
	note->attach(plot);

	return plot;
}


// Diagramm mit 3x3 Markern, welche alle Ausrichtungen für einen Linienstil zeigen
QwtPlot * createAlignmentPlot(const QString & title, QwtPlotMarker::LineStyle lineStyle,
							  Qt::Orientation labelOrientation)
{
	QwtPlot * plot = new QwtPlot;
	plot->setContentsMargins(8,8,8,8);
	plot->setCanvasBackground(Qt::white);
	plot->enableAxis(QwtPlot::xBottom, false);
	plot->enableAxis(QwtPlot::yLeft, false);
	plot->setAxisScale(QwtPlot::xBottom, 0, 10);
	plot->setAxisScale(QwtPlot::yLeft, 0, 10);

	QwtText plotTitle(title);
	QFont titleFont(qApp->font());
	titleFont.setPointSize(10);
	titleFont.setBold(true);
	plotTitle.setFont(titleFont);
	plot->setTitle(plotTitle);

	const double x[3] = {3, 5, 7};
	const double y[3] = {7, 5, 3};
	const Qt::Alignment horizontal[3] = {Qt::AlignLeft, Qt::AlignHCenter, Qt::AlignRight};
	const Qt::Alignment vertical[3] = {Qt::AlignTop, Qt::AlignVCenter, Qt::AlignBottom};
	const char * const horizontalNames[3] = {"Left", "HCenter", "Right"};
	const char * const verticalNames[3] = {"Top", "VCenter", "Bottom"};

	QFont labelFont(qApp->font());
	labelFont.setPointSize(8);

	for (int i = 0; i < 3; ++i) {
		for (int j = 0; j < 3; ++j) {
			QwtPlotMarker * marker = new QwtPlotMarker;
			marker->setValue(x[i], y[j]);
			marker->setLineStyle(lineStyle);
			marker->setLinePen(QColor(150,180,230), 1);

			QwtText label(QString("%1 | %2").arg(horizontalNames[i], verticalNames[j]));
			label.setFont(labelFont);
			label.setColor(Qt::black); // sonst wird die Linienfarbe verwendet
			marker->setLabel(label);
			marker->setLabelAlignment(horizontal[i] | vertical[j]);
			marker->setLabelOrientation(labelOrientation);

			// Bei HLine und VLine liegt der Punkt (x,y) nicht am Label, daher kein Symbol
			if (lineStyle == QwtPlotMarker::NoLine || lineStyle == QwtPlotMarker::Cross) {
				QwtSymbol * symbol = new QwtSymbol(QwtSymbol::Rect);
				symbol->setSize(7);
				symbol->setPen(QColor(200,0,0), 1);
				symbol->setBrush(QColor(255,170,150));
				marker->setSymbol(symbol);
			}
			marker->attach(plot);
		}
	}
	return plot;
}


int main(int argc, char * argv[]) {
	QApplication a(argc, argv);

	QWidget * alignment = new QWidget;
	QGridLayout * gridLay = new QGridLayout(alignment);
	gridLay->addWidget(createAlignmentPlot("NoLine", QwtPlotMarker::NoLine, Qt::Horizontal), 0, 0);
	gridLay->addWidget(createAlignmentPlot("Cross", QwtPlotMarker::Cross, Qt::Horizontal), 0, 1);
	gridLay->addWidget(createAlignmentPlot("HLine", QwtPlotMarker::HLine, Qt::Horizontal), 1, 0);
	gridLay->addWidget(createAlignmentPlot("VLine", QwtPlotMarker::VLine, Qt::Horizontal), 1, 1);

	QWidget * orientation = new QWidget;
	gridLay = new QGridLayout(orientation);
	gridLay->addWidget(createAlignmentPlot("NoLine", QwtPlotMarker::NoLine, Qt::Vertical), 0, 0);
	gridLay->addWidget(createAlignmentPlot("VLine", QwtPlotMarker::VLine, Qt::Vertical), 0, 1);

	QTabWidget w;
	w.addTab(createVariantsPlot(), "Varianten");
	w.addTab(alignment, "Ausrichtung");
	w.addTab(orientation, "Gedrehte Labels");
	w.setWindowTitle("MarkerGallery");
	w.resize(760, 640);
	w.show();

	return a.exec();
}
