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

#include <QApplication>
#include <QComboBox>
#include <QFile>
#include <QFormLayout>
#include <QVBoxLayout>

#include <cmath>

#include <qwt_legend.h>
#include <qwt_plot_curve.h>
#include <qwt_plot_grid.h>
#include <qwt_plot_marker.h>
#include <qwt_plot_zoomer.h>
#include <qwt_text.h>

#include "StyledPlot.h"

// Fügt dem Diagramm eine gedämpfte Schwingung hinzu
void addCurve(QwtPlot * plot, const QString & title, double damping) {
	QVector<double> x, y;
	for (int i = 0; i <= 500; ++i) {
		double t = i*0.02;
		x.append(t);
		y.append(std::exp(-damping*t)*std::cos(3*t));
	}
	QwtPlotCurve * curve = new QwtPlotCurve(title);
	curve->setRenderHint(QwtPlotItem::RenderAntialiased, true);
	curve->setSamples(x, y);
	curve->attach(plot);
}


// Lädt ein Stylesheet und setzt es für die gesamte Anwendung
void setAppStyleSheet(const QString & fileName) {
	QFile f(fileName);
	if (f.open(QFile::ReadOnly))
		qApp->setStyleSheet( QString::fromUtf8(f.readAll()) );
	else
		qApp->setStyleSheet(QString());
}


int main(int argc, char * argv[]) {
	QApplication a(argc, argv);

	// Das Diagramm wird nur mit Inhalt gefüllt. Farben, Schriften, Ränder etc.
	// kommen komplett aus dem Stylesheet
	StyledPlot * plot = new StyledPlot;
	plot->setTitle("Gedämpfte Schwingung");
	plot->setFooter("Beispiel aus dem Qwt Entwicklerhandbuch");
	plot->setAxisTitle(QwtPlot::xBottom, "Zeit [s]");
	plot->setAxisTitle(QwtPlot::yLeft, "Auslenkung [mm]");
	plot->setAxisScale(QwtPlot::xBottom, 0, 10);
	plot->insertLegend(new QwtLegend, QwtPlot::BottomLegend);

	QwtPlotGrid * grid = new QwtPlotGrid;
	grid->enableXMin(true);
	grid->enableYMin(true);
	grid->setMinorPen(Qt::black, 0, Qt::DotLine);
	grid->attach(plot);

	addCurve(plot, "D = 0,1", 0.1);
	addCurve(plot, "D = 0,3", 0.3);
	addCurve(plot, "D = 0,8", 0.8);

	QwtPlotMarker * marker = new QwtPlotMarker;
	marker->setLineStyle(QwtPlotMarker::VLine);
	marker->setValue(6.5, 0);
	marker->setLabel(QwtText("Messende"));
	marker->setLabelAlignment(Qt::AlignRight | Qt::AlignTop);
	marker->attach(plot);

	QwtPlotZoomer * zoomer = new QwtPlotZoomer(plot->canvas());
	zoomer->setTrackerMode(QwtPicker::AlwaysOn);

	// Auswahlbox zum Umschalten des Stylesheets
	QComboBox * combo = new QComboBox;
	combo->addItem("Hell", ":/styles/light.qss");
	combo->addItem("Dunkel", ":/styles/dark.qss");
	combo->addItem("Ohne Stylesheet", QString());
	QObject::connect(combo, QOverload<int>::of(&QComboBox::currentIndexChanged), [combo](int index) {
		setAppStyleSheet(combo->itemData(index).toString());
	});
	setAppStyleSheet(":/styles/light.qss");

	QWidget w;
	QFormLayout * formLayout = new QFormLayout;
	formLayout->addRow("Stylesheet:", combo);
	QVBoxLayout * layout = new QVBoxLayout(&w);
	layout->addLayout(formLayout);
	layout->addWidget(plot, 1);
	w.setWindowTitle("PlotStyling");
	w.resize(700, 500);
	w.show();

	return a.exec();
}
