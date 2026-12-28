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
#include <QDateTime>
#include <QGridLayout>
#include <QTabWidget>
#include <QVBoxLayout>

#include <cmath>

#include <QwtDate>
#include <QwtDateScaleDraw>
#include <QwtDateScaleEngine>
#include <QwtInterval>
#include <QwtLinearColorMap>
#include <QwtLinearScaleEngine>
#include <QwtLogScaleEngine>
#include <QwtPlot>
#include <QwtPlotCurve>
#include <QwtPlotGrid>
#include <QwtPlotLayout>
#include <QwtPlotSpectrogram>
#include <QwtPowerTransform>
#include <QwtScaleDiv>
#include <QwtScaleDraw>
#include <QwtScaleWidget>
#include <QwtText>


// Zeichnet große Zahlen mit Kürzel und Einheit, z.B. "1,5 kW" statt "1500"
class PowerScaleDraw : public QwtScaleDraw {
public:
	QwtText label(double value) const override {
		const QLocale locale;
		if (std::fabs(value) >= 1e6)
			return locale.toString(value/1e6) + " MW";
		if (std::fabs(value) >= 1e3)
			return locale.toString(value/1e3) + " kW";
		return locale.toString(value) + " W";
	}
};


// Temperaturfeld mit zwei Wärmequellen
class TemperatureField : public QwtRasterData {
public:
	TemperatureField() {
		setAttribute(QwtRasterData::WithoutGaps, true);
	}

	QwtInterval interval(Qt::Axis axis) const override {
		switch (axis) {
			case Qt::XAxis : return QwtInterval(0, 6);
			case Qt::YAxis : return QwtInterval(0, 4);
			default        : return QwtInterval(15, 35); // Wertebereich für die Farben
		}
	}

	double value(double x, double y) const override {
		return 16 + 18*std::exp(-((x-1.8)*(x-1.8) + (y-2.6)*(y-2.6))/1.2)
				  + 10*std::exp(-((x-4.4)*(x-4.4) + (y-1.3)*(y-1.3))/1.6);
	}
};


// Erstellt die Farbtabelle. Spektrogramm und Farblegende brauchen jeweils ein eigenes Objekt.
QwtColorMap * createColorMap() {
	QwtLinearColorMap * colorMap = new QwtLinearColorMap(QColor(20,40,120), QColor(180,0,30));
	colorMap->addColorStop(0.3, QColor(0,160,200));
	colorMap->addColorStop(0.6, QColor(250,230,90));
	return colorMap;
}


// Leeres Diagramm mit einheitlichen Grundeinstellungen
QwtPlot * createPlot(const QString & title = QString()) {
	QwtPlot * plot = new QwtPlot;
	plot->setContentsMargins(8,8,8,8);
	plot->setCanvasBackground(Qt::white);
	if (!title.isEmpty()) {
		QwtText plotTitle(title);
		QFont titleFont(qApp->font());
		titleFont.setPointSize(10);
		titleFont.setBold(true);
		plotTitle.setFont(titleFont);
		plot->setTitle(plotTitle);
	}
	return plot;
}


QwtPlotCurve * addCurve(QwtPlot * plot, const QVector<double> & x, const QVector<double> & y, const QColor & color) {
	QwtPlotCurve * curve = new QwtPlotCurve;
	curve->setPen(color, 2);
	curve->setRenderHint(QwtPlotItem::RenderAntialiased, true);
	curve->setSamples(x, y);
	curve->attach(plot);
	return curve;
}


void addGrid(QwtPlot * plot) {
	QwtPlotGrid * grid = new QwtPlotGrid;
	grid->setMajorPen(QColor(200,200,200), 0, Qt::DotLine);
	grid->attach(plot);
}


// Einführungsbeispiel: Leistung und Ertrag einer Photovoltaikanlage auf zwei y-Achsen
QwtPlot * createIntroPlot() {
	const QColor powerColor(200,110,0);
	const QColor energyColor(0,90,170);

	// Leistung [kW] zwischen 6 und 20 Uhr, Ertrag [kWh] als Summe darüber
	QVector<double> time, power, energy;
	const double dt = 0.1;
	double sum = 0;
	for (int i = 0; i <= 240; ++i) {
		const double t = i*dt;
		const double p = (t > 6 && t < 20) ? 8.6*std::pow(std::sin(M_PI*(t - 6)/14), 1.5) : 0;
		sum += p*dt;
		time.append(t);
		power.append(p);
		energy.append(sum);
	}

	QwtPlot * plot = createPlot();
	addGrid(plot);

	// Rechte y-Achse ist standardmäßig ausgeblendet
	plot->setAxisVisible(QwtPlot::yRight, true);

	plot->setAxisTitle(QwtPlot::xBottom, QwtText("Uhrzeit [h]"));
	QwtText powerTitle("Leistung [kW]");
	powerTitle.setColor(powerColor);
	plot->setAxisTitle(QwtPlot::yLeft, powerTitle);
	QwtText energyTitle("Ertrag [kWh]");
	energyTitle.setColor(energyColor);
	plot->setAxisTitle(QwtPlot::yRight, energyTitle);

	// x-Achse mit festem Bereich und fester Schrittweite, y-Achsen skalieren automatisch
	plot->setAxisScale(QwtPlot::xBottom, 0, 24, 4);

	QwtPlotCurve * powerCurve = addCurve(plot, time, power, powerColor);
	powerCurve->setAxes(QwtPlot::xBottom, QwtPlot::yLeft); // Standard

	QwtPlotCurve * energyCurve = addCurve(plot, time, energy, energyColor);
	energyCurve->setAxes(QwtPlot::xBottom, QwtPlot::yRight);

	plot->replot();
	return plot;
}


// Skala ohne Diagramm, zeigt den Einfluss von maxMajor und maxMinor
QwtScaleWidget * createStepScale(int maxMajor, int maxMinor) {
	QwtScaleWidget * scale = new QwtScaleWidget(QwtScaleDraw::BottomScale);
	scale->setScaleDiv(QwtLinearScaleEngine().divideScale(0, 100, maxMajor, maxMinor));
	scale->setMinBorderDist(20, 20);
	scale->setTitle(QwtText(QString("maxMajor = %1, maxMinor = %2").arg(maxMajor).arg(maxMinor)));
	return scale;
}


QWidget * createStepsWidget() {
	QWidget * w = new QWidget;
	QVBoxLayout * lay = new QVBoxLayout(w);
	lay->setSpacing(14);
	lay->addWidget(createStepScale(8, 5)); // Standardwerte
	lay->addWidget(createStepScale(10, 5));
	lay->addWidget(createStepScale(10, 10));
	lay->addWidget(createStepScale(4, 5));
	lay->addWidget(createStepScale(5, 0));
	return w;
}


// Die gleiche Kurve (y = 12...87) mit verschiedenen Autoscale-Optionen
QwtPlot * createAutoscalePlot(const QString & title, QwtScaleEngine::Attributes attributes,
							  double lowerMargin = 0, double upperMargin = 0)
{
	QwtPlot * plot = createPlot(title);
	addGrid(plot);
	plot->setAxisVisible(QwtPlot::xBottom, false);

	QVector<double> x, y;
	for (int i = 0; i <= 100; ++i) {
		x.append(i);
		y.append(49.5 - 37.5*std::cos(i*0.01*3*M_PI));
	}
	addCurve(plot, x, y, QColor(0,40,180));

	QwtScaleEngine * engine = plot->axisScaleEngine(QwtPlot::yLeft);
	engine->setAttributes(attributes);
	engine->setMargins(lowerMargin, upperMargin);
	plot->replot();
	return plot;
}


QWidget * createAutoscaleWidget() {
	QWidget * w = new QWidget;
	QGridLayout * lay = new QGridLayout(w);
	lay->addWidget(createAutoscalePlot("NoAttribute", QwtScaleEngine::NoAttribute), 0, 0);
	lay->addWidget(createAutoscalePlot("Floating", QwtScaleEngine::Floating), 0, 1);
	lay->addWidget(createAutoscalePlot("Floating + setMargins()", QwtScaleEngine::Floating, 5, 20), 0, 2);
	lay->addWidget(createAutoscalePlot("IncludeReference", QwtScaleEngine::IncludeReference), 1, 0);
	lay->addWidget(createAutoscalePlot("Symmetric", QwtScaleEngine::Symmetric), 1, 1);
	lay->addWidget(createAutoscalePlot("Inverted", QwtScaleEngine::Inverted), 1, 2);
	return w;
}


// Die gleichen Kurven mit verschiedenen Transformationen, das Plot übernimmt das ScaleEngine-Objekt
QwtPlot * createTransformationPlot(const QString & title, QwtScaleEngine * engine) {
	QwtPlot * plot = createPlot(title);
	addGrid(plot);

	QVector<double> x, y1, y2;
	for (int i = 0; i <= 90; ++i) {
		const double v = 1 + 0.1*i;
		x.append(v);
		y1.append(std::pow(10, 0.3*v));
		y2.append(10*v*v);
	}
	addCurve(plot, x, y1, QColor(0,40,180));
	addCurve(plot, x, y2, QColor(200,60,0));

	plot->setAxisScale(QwtPlot::xBottom, 0, 10, 2);
	plot->setAxisScaleEngine(QwtPlot::yLeft, engine);
	plot->setAxisMaxMinor(QwtPlot::yLeft, 10); // Teilstriche bei 2,3,4...9 auf der Log-Achse
	plot->replot();
	return plot;
}


QWidget * createTransformationWidget() {
	QwtLinearScaleEngine * sqrtEngine = new QwtLinearScaleEngine;
	sqrtEngine->setTransformation(new QwtPowerTransform(2)); // ScaleEngine wird Besitzer

	QWidget * w = new QWidget;
	QGridLayout * lay = new QGridLayout(w);
	lay->addWidget(createTransformationPlot("QwtLinearScaleEngine", new QwtLinearScaleEngine), 0, 0);
	lay->addWidget(createTransformationPlot("QwtLogScaleEngine", new QwtLogScaleEngine), 0, 1);
	lay->addWidget(createTransformationPlot("QwtPowerTransform(2)", sqrtEngine), 0, 2);
	return w;
}


// Zeitachse mit angepassten Datumsformaten
QwtPlot * createDatePlot() {
	QwtPlot * plot = createPlot();
	addGrid(plot);

	const QDateTime start(QDate(2026,3,1), QTime(0,0));
	QVector<double> x, y;
	for (int i = 0; i <= 3*24; ++i) {
		x.append(QwtDate::toDouble(start.addSecs(i*3600)));
		y.append(8 + 0.05*i - 5*std::cos((i - 3)*M_PI/12));
	}
	addCurve(plot, x, y, QColor(200,60,0));

	plot->setAxisScaleEngine(QwtPlot::xBottom, new QwtDateScaleEngine(Qt::LocalTime));
	QwtDateScaleDraw * dateDraw = new QwtDateScaleDraw(Qt::LocalTime);
	dateDraw->setDateFormat(QwtDate::Hour, "hh:mm\ndd.MM.");
	dateDraw->setDateFormat(QwtDate::Day, "ddd\ndd.MM.");
	plot->setAxisScaleDraw(QwtPlot::xBottom, dateDraw);

	plot->setAxisTitle(QwtPlot::yLeft, QwtText("Temperatur [°C]"));
	plot->replot();
	return plot;
}


// Skalen mit verändertem Erscheinungsbild
QWidget * createScaleDrawWidget() {
	QWidget * w = new QWidget;
	QVBoxLayout * lay = new QVBoxLayout(w);
	lay->setSpacing(14);

	QwtScaleWidget * scales[5];
	for (int i = 0; i < 5; ++i) {
		scales[i] = new QwtScaleWidget(QwtScaleDraw::BottomScale);
		scales[i]->setMinBorderDist(35, 35);
		lay->addWidget(scales[i]);
	}

	// 1. Standard
	scales[0]->setTitle(QwtText("Standard"));

	// 2. Dickere Linien, andere Strichlängen, mehr Abstand zu den Zahlen
	QwtScaleDraw * strong = scales[1]->scaleDraw();
	strong->setPenWidthF(2);
	strong->setTickLength(QwtScaleDiv::MajorTick, 14);
	strong->setTickLength(QwtScaleDiv::MediumTick, 8);
	strong->setTickLength(QwtScaleDiv::MinorTick, 3);
	strong->setSpacing(8);
	scales[1]->setTitle(QwtText("Linienbreite, Strichlängen und Abstand"));

	// 3. Nur Zahlen
	QwtScaleDraw * labelsOnly = scales[2]->scaleDraw();
	labelsOnly->enableComponent(QwtAbstractScaleDraw::Backbone, false);
	labelsOnly->enableComponent(QwtAbstractScaleDraw::Ticks, false);
	scales[2]->setTitle(QwtText("ohne Backbone und Ticks"));

	// 4. Gedrehte Zahlen
	scales[3]->setLabelRotation(-45);
	scales[3]->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
	scales[3]->setTitle(QwtText("gedrehte Beschriftung"));

	// 5. Eigene Beschriftung
	scales[4]->setScaleDraw(new PowerScaleDraw);
	scales[4]->setTitle(QwtText("eigene label()-Funktion"));

	for (int i = 0; i < 5; ++i)
		scales[i]->setScaleDiv(QwtLinearScaleEngine().divideScale(0, i < 3 ? 100 : 2000, 10, 5));
	return w;
}


// Ausrichtung der Zeichenfläche an den Skalen
QwtPlot * createAlignmentPlot(const QString & title, bool align) {
	QwtPlot * plot = createPlot(title);
	addGrid(plot);
	addCurve(plot, {0,2,4,6,8,10}, {0,30,45,80,70,100}, QColor(0,40,180));
	if (align)
		plot->plotLayout()->setAlignCanvasToScales(true);
	else
		plot->plotLayout()->setCanvasMargin(15); // zur Verdeutlichung, Standard sind 4 Pixel
	plot->replot();
	return plot;
}


QWidget * createAlignmentWidget() {
	QWidget * w = new QWidget;
	QGridLayout * lay = new QGridLayout(w);
	lay->addWidget(createAlignmentPlot("setCanvasMargin(15)", false), 0, 0);
	lay->addWidget(createAlignmentPlot("setAlignCanvasToScales(true)", true), 0, 1);
	return w;
}


// Farbverlaufsdiagramm mit Farblegende an der gewählten Achse
QwtPlot * createColorBarPlot(QwtAxisId colorAxis, int colorBarWidth) {
	QwtPlot * plot = createPlot();
	plot->setAxisTitle(QwtPlot::xBottom, QwtText("Breite [m]"));
	plot->setAxisTitle(QwtPlot::yLeft, QwtText("Höhe [m]"));

	QwtPlotSpectrogram * spectro = new QwtPlotSpectrogram;
	spectro->setData(new TemperatureField);
	spectro->setColorMap(createColorMap());
	spectro->attach(plot);

	// Achse auf den Wertebereich der Farben einstellen
	const QwtInterval zInterval = spectro->data()->interval(Qt::ZAxis);
	plot->setAxisVisible(colorAxis, true);
	plot->setAxisScale(colorAxis, zInterval.minValue(), zInterval.maxValue());
	plot->setAxisTitle(colorAxis, QwtText("Temperatur [°C]"));

	// Farbbalken einschalten, das Widget wird Besitzer der Farbtabelle
	QwtScaleWidget * colorScale = plot->axisWidget(colorAxis);
	colorScale->setColorBarEnabled(true);
	colorScale->setColorBarWidth(colorBarWidth);
	colorScale->setColorMap(zInterval, createColorMap());

	// Farbbalken und Zeichenfläche sollen gleich hoch sein
	plot->plotLayout()->setAlignCanvasToScales(true);
	plot->replot();
	return plot;
}


QWidget * createColorBarWidget() {
	QWidget * w = new QWidget;
	QGridLayout * lay = new QGridLayout(w);
	lay->addWidget(createColorBarPlot(QwtPlot::yRight, 16), 0, 0);
	lay->addWidget(createColorBarPlot(QwtPlot::xTop, 10), 0, 1);
	return w;
}


int main(int argc, char * argv[]) {
	QApplication a(argc, argv);

	QTabWidget w;
	w.addTab(createIntroPlot(), "Einführung");
	w.addTab(createStepsWidget(), "Schrittweiten");
	w.addTab(createAutoscaleWidget(), "Autoscale");
	w.addTab(createTransformationWidget(), "Transformationen");
	w.addTab(createDatePlot(), "Zeitachse");
	w.addTab(createScaleDrawWidget(), "Skalen zeichnen");
	w.addTab(createAlignmentWidget(), "Ausrichtung");
	w.addTab(createColorBarWidget(), "Farblegende");
	w.setWindowTitle("AxesGallery");
	w.resize(820, 560);
	w.show();

	return a.exec();
}
