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
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QTabWidget>

#include <cmath>
#include <memory>

#include <QwtColorMap>
#include <QwtInterval>
#include <QwtLogScaleEngine>
#include <QwtPlot>
#include <QwtPlotLayout>
#include <QwtPlotShapeItem>
#include <QwtPlotSpectrogram>
#include <QwtRasterData>
#include <QwtScaleMap>
#include <QwtScaleWidget>
#include <QwtText>

#include <qwt_painter.h>

// *** Farbtabellen ***

// Rechnet einen Wert in die Position eines Farbstopps (0...1) um
double stopPosition(const QwtInterval & range, double value) {
	return (value - range.minValue())/range.width();
}


const QwtInterval TEMPERATURE_RANGE(15, 35); // in [°C]


// Fließende Farbübergänge
QwtColorMap * createScaledColorMap() {
	QwtLinearColorMap * colorMap = new QwtLinearColorMap(QColor(20,40,120), QColor(180,0,30));
	colorMap->addColorStop(0.3, QColor(0,160,200));
	colorMap->addColorStop(0.6, QColor(250,230,90));
	return colorMap;
}


// Vier Temperaturklassen mit festen Farben: < 19 °C, 19-24 °C, 24-28 °C, > 28 °C
QwtColorMap * createClassColorMap() {
	const QColor tooHot(200,50,40);
	QwtLinearColorMap * colorMap = new QwtLinearColorMap(QColor(80,130,210), tooHot);
	colorMap->setMode(QwtLinearColorMap::FixedColors);
	colorMap->addColorStop(stopPosition(TEMPERATURE_RANGE, 19), QColor(110,190,100));
	colorMap->addColorStop(stopPosition(TEMPERATURE_RANGE, 24), QColor(250,200,70));
	colorMap->addColorStop(stopPosition(TEMPERATURE_RANGE, 28), tooHot);
	return colorMap;
}


// Zwei Farbverläufe mit einem Sprung beim Grenzwert 24 °C
QwtColorMap * createThresholdColorMap() {
	const double threshold = stopPosition(TEMPERATURE_RANGE, 24);
	QwtLinearColorMap * colorMap = new QwtLinearColorMap(QColor(30,60,140), QColor(170,0,20));
	colorMap->addColorStop(threshold, QColor(200,225,245)); // Farbe unterhalb des Grenzwerts
	colorMap->addColorStop(threshold, QColor(255,215,120)); // Farbe ab dem Grenzwert
	return colorMap;
}


// Angenäherte Viridis-Farbtabelle
QwtLinearColorMap * createViridisColorMap() {
	QwtLinearColorMap * colorMap = new QwtLinearColorMap(QColor(0x440154), QColor(0xfde725));
	colorMap->addColorStop(0.25, QColor(0x3b528b));
	colorMap->addColorStop(0.50, QColor(0x21918c));
	colorMap->addColorStop(0.75, QColor(0x5ec962));
	return colorMap;
}


// Regenbogenfarben von Blau nach Rot
QwtColorMap * createRainbowColorMap() {
	QwtHueColorMap * colorMap = new QwtHueColorMap;
	colorMap->setHueInterval(240, 0);
	return colorMap;
}


// Alle Farbtöne im Kreis, Anfang und Ende sind gleich
QwtColorMap * createCyclicColorMap() {
	QwtHueColorMap * colorMap = new QwtHueColorMap;
	colorMap->setHueInterval(0, 360);
	colorMap->setSaturation(170);
	colorMap->setValue(230);
	return colorMap;
}


// Divergierende Farbtabelle mit neutraler Mitte
QwtColorMap * createDivergingColorMap() {
	QwtLinearColorMap * colorMap = new QwtLinearColorMap(QColor(30,80,170), QColor(180,20,40));
	colorMap->addColorStop(0.5, QColor(245,245,245));
	return colorMap;
}


// Halbtransparentes Rot
QwtColorMap * createOverlayColorMap() {
	QwtAlphaColorMap * colorMap = new QwtAlphaColorMap(QColor(210,30,0));
	colorMap->setAlphaInterval(0, 220);
	return colorMap;
}


// Farbtabelle mit logarithmischer Zuordnung, der Wertebereich muss größer als 0 sein
class LogColorMap : public QwtLinearColorMap {
public:
	LogColorMap(const QColor & from, const QColor & to) : QwtLinearColorMap(from, to) {}

	QRgb rgb(const QwtInterval & interval, double value) const override {
		if (value <= interval.minValue())
			return QwtLinearColorMap::rgb(interval, value); // auch Werte <= 0
		const QwtInterval logInterval(std::log10(interval.minValue()), std::log10(interval.maxValue()));
		return QwtLinearColorMap::rgb(logInterval, std::log10(value));
	}
};


void addConcentrationStops(QwtLinearColorMap * colorMap) {
	colorMap->addColorStop(0.25, QColor(150,200,220));
	colorMap->addColorStop(0.50, QColor(250,220,110));
	colorMap->addColorStop(0.75, QColor(230,110,40));
}


QwtColorMap * createLinearConcentrationColorMap() {
	QwtLinearColorMap * colorMap = new QwtLinearColorMap(QColor(245,245,245), QColor(130,0,40));
	addConcentrationStops(colorMap);
	return colorMap;
}


QwtColorMap * createLogConcentrationColorMap() {
	LogColorMap * colorMap = new LogColorMap(QColor(245,245,245), QColor(130,0,40));
	addConcentrationStops(colorMap);
	return colorMap;
}


// Rechnet die Farben einer anderen Farbtabelle in Graustufen um
class GrayColorMap : public QwtColorMap {
public:
	explicit GrayColorMap(QwtColorMap * colorMap) : m_colorMap(colorMap) {}

	QRgb rgb(const QwtInterval & interval, double value) const override {
		const int gray = qGray(m_colorMap->rgb(interval, value));
		return qRgb(gray, gray, gray);
	}

private:
	std::unique_ptr<QwtColorMap> m_colorMap;
};


// *** Farbstreifen ***

// Zeigt eine Farbtabelle als Streifen vor einem Schachbrettmuster an
class ColorStrip : public QWidget {
public:
	// Farbstreifen wird Besitzer der Farbtabelle
	explicit ColorStrip(QwtColorMap * colorMap) : m_colorMap(colorMap) {
		setMinimumSize(200, 26);
	}

protected:
	void paintEvent(QPaintEvent *) override {
		QPainter painter(this);
		// Hintergrund, damit man transparente Farben erkennt
		painter.fillRect(rect(), Qt::white);
		const int s = height()/2;
		for (int i = 0; i*s < width(); ++i)
			painter.fillRect(i*s, (i % 2)*s, s, s, QColor(200,200,200));

		QwtScaleMap scaleMap;
		scaleMap.setScaleInterval(0, 1);
		QwtPainter::drawColorBar(&painter, *m_colorMap, QwtInterval(0, 1), scaleMap, Qt::Horizontal, rect());
	}

private:
	std::unique_ptr<QwtColorMap> m_colorMap;
};


void addStrip(QGridLayout * lay, const QString & label, QwtColorMap * colorMap) {
	const int row = lay->rowCount();
	lay->addWidget(new QLabel(label), row, 0);
	lay->addWidget(new ColorStrip(colorMap), row, 1);
	lay->setColumnStretch(1, 1);
}


// Übersicht über die Farbtabellenklassen
QWidget * createOverview() {
	QWidget * w = new QWidget;
	QGridLayout * lay = new QGridLayout(w);
	addStrip(lay, "QwtLinearColorMap (Standard)", new QwtLinearColorMap);
	addStrip(lay, "QwtLinearColorMap, ScaledColors", createScaledColorMap());
	addStrip(lay, "QwtLinearColorMap, FixedColors", createClassColorMap());
	addStrip(lay, "QwtHueColorMap", new QwtHueColorMap);
	addStrip(lay, "QwtSaturationValueColorMap", new QwtSaturationValueColorMap);
	addStrip(lay, "QwtAlphaColorMap", new QwtAlphaColorMap(QColor(210,30,0)));
	return w;
}


// Vergleich der Helligkeitsverläufe
QWidget * createBrightnessStrips() {
	QWidget * w = new QWidget;
	QGridLayout * lay = new QGridLayout(w);
	addStrip(lay, "Regenbogen", createRainbowColorMap());
	addStrip(lay, "in Graustufen", new GrayColorMap(createRainbowColorMap()));
	addStrip(lay, "Viridis", createViridisColorMap());
	addStrip(lay, "in Graustufen", new GrayColorMap(createViridisColorMap()));
	return w;
}


// *** Beispieldaten ***

// Raumtemperatur in [°C]
double temperature(double x, double y) {
	return 16 + 18*std::exp(-((x-1.8)*(x-1.8) + (y-2.6)*(y-2.6))/1.2)
			  + 10*std::exp(-((x-4.4)*(x-4.4) + (y-1.3)*(y-1.3))/1.6);
}


// Abweichung vom Sollwert in [K], Werte zwischen -2 und 6
double deviation(double x, double y) {
	return 6*std::exp(-0.9*(x - 1.8)*(x - 1.8) - 0.8*(y - 2.4)*(y - 2.4))
		 - 2*std::exp(-0.6*(x - 4.4)*(x - 4.4) - 0.6*(y - 1.6)*(y - 1.6));
}


// Windrichtung in einem Wirbel, Winkel zwischen 0 und 360°
double windDirection(double x, double y) {
	const double angle = std::atan2(y, x)*180/M_PI;
	return angle < 0 ? angle + 360 : angle;
}


// Schadstoffkonzentration um zwei Quellen in [mg/m3], Werte über mehrere Größenordnungen
double concentration(double x, double y) {
	return 1000*std::exp(-2.2*std::hypot(x - 1.8, y - 2.4))
		  + 100*std::exp(-2.2*std::hypot(x - 4.6, y - 1.2));
}


class FieldData : public QwtRasterData {
public:
	typedef double (*Function)(double, double);

	FieldData(Function f, const QwtInterval & xRange, const QwtInterval & yRange, const QwtInterval & zRange) :
		m_function(f), m_intervals{xRange, yRange, zRange}
	{
		setAttribute(QwtRasterData::WithoutGaps, true);
	}

	QwtInterval interval(Qt::Axis axis) const override { return m_intervals[axis]; }
	double value(double x, double y) const override { return m_function(x, y); }

private:
	Function    m_function;
	QwtInterval m_intervals[3];
};


// *** Diagramme ***

typedef QwtColorMap * (*ColorMapFactory)();

// Erstellt ein Spektrogramm mit Farblegende. Farblegende und Spektrogramm benötigen
// jeweils eine eigene Farbtabelle, daher wird hier die Erstellungsfunktion übergeben.
QwtPlot * createFieldPlot(const QString & title, FieldData * data, ColorMapFactory createColorMap,
						  const QString & colorAxisTitle)
{
	QwtPlot * plot = new QwtPlot;
	plot->setMinimumSize(200, 150);
	plot->setCanvasBackground(Qt::white);
	QwtText t(title);
	QFont f(plot->font());
	f.setPointSize(10);
	f.setBold(true);
	t.setFont(f);
	plot->setTitle(t);

	const QwtInterval xRange = data->interval(Qt::XAxis);
	const QwtInterval yRange = data->interval(Qt::YAxis);
	const QwtInterval zRange = data->interval(Qt::ZAxis);
	plot->setAxisScale(QwtPlot::xBottom, xRange.minValue(), xRange.maxValue());
	plot->setAxisScale(QwtPlot::yLeft, yRange.minValue(), yRange.maxValue());

	QwtPlotSpectrogram * spectro = new QwtPlotSpectrogram;
	spectro->setRenderThreadCount(0);
	spectro->setCachePolicy(QwtPlotRasterItem::PaintCache);
	spectro->setColorMap(createColorMap());
	spectro->setData(data);
	spectro->attach(plot);

	plot->setAxisVisible(QwtPlot::yRight, true);
	plot->setAxisScale(QwtPlot::yRight, zRange.minValue(), zRange.maxValue());
	QwtText axisTitle(colorAxisTitle);
	f.setBold(false);
	axisTitle.setFont(f);
	plot->setAxisTitle(QwtPlot::yRight, axisTitle);
	QwtScaleWidget * colorScale = plot->axisWidget(QwtPlot::yRight);
	colorScale->setColorBarEnabled(true);
	colorScale->setColorBarWidth(14);
	colorScale->setColorMap(zRange, createColorMap());
	plot->plotLayout()->setAlignCanvasToScales(true);
	return plot;
}


FieldData * createRoomData(FieldData::Function f, const QwtInterval & zRange) {
	return new FieldData(f, QwtInterval(0, 6), QwtInterval(0, 4), zRange);
}


// Fließende Übergänge, feste Farben und Farbsprung
QWidget * createLinearPlots() {
	QWidget * w = new QWidget;
	QGridLayout * lay = new QGridLayout(w);
	const QString axisTitle("Temperatur [°C]");
	lay->addWidget(createFieldPlot("ScaledColors", createRoomData(temperature, TEMPERATURE_RANGE),
								   createScaledColorMap, axisTitle), 0, 0);
	lay->addWidget(createFieldPlot("FixedColors", createRoomData(temperature, TEMPERATURE_RANGE),
								   createClassColorMap, axisTitle), 0, 1);
	lay->addWidget(createFieldPlot("Farbsprung bei 24 °C", createRoomData(temperature, TEMPERATURE_RANGE),
								   createThresholdColorMap, axisTitle), 0, 2);
	return w;
}


// Winkel mit normaler und mit zyklischer Farbtabelle
QWidget * createCyclicPlots() {
	QWidget * w = new QWidget;
	QGridLayout * lay = new QGridLayout(w);
	const QwtInterval range(-2, 2);
	const char * const titles[2] = {"QwtLinearColorMap", "QwtHueColorMap, 0 bis 360"};
	const ColorMapFactory factories[2] = {createScaledColorMap, createCyclicColorMap};
	for (int k = 0; k < 2; ++k) {
		QwtPlot * plot = createFieldPlot(titles[k], new FieldData(windDirection, range, range, QwtInterval(0, 360)),
										 factories[k], "Windrichtung [°]");
		plot->setAxisScale(QwtPlot::yRight, 0, 360, 90);
		lay->addWidget(plot, 0, k);
	}
	return w;
}


// Abweichungen mit positivem und negativem Vorzeichen
QWidget * createDivergingPlots() {
	QWidget * w = new QWidget;
	QGridLayout * lay = new QGridLayout(w);
	const QwtInterval range(-2, 6);
	lay->addWidget(createFieldPlot("Wertebereich -2 bis 6", createRoomData(deviation, range),
								   createDivergingColorMap, "Abweichung [K]"), 0, 0);
	lay->addWidget(createFieldPlot("symmetrischer Wertebereich", createRoomData(deviation, range.symmetrize(0)),
								   createDivergingColorMap, "Abweichung [K]"), 0, 1);
	return w;
}


// Halbtransparentes Spektrogramm über einem Grundriss
QwtPlot * createOverlayPlot() {
	QwtPlot * plot = createFieldPlot(QString(), createRoomData(temperature, QwtInterval(16, 35)),
									 createOverlayColorMap, "Temperatur [°C]");
	plot->setTitle(QwtText());
	plot->setContentsMargins(8,8,8,8);

	// Wände als Rechtecke
	QPainterPath walls;
	walls.setFillRule(Qt::WindingFill);
	walls.addRect(0, 0, 6, 0.15);
	walls.addRect(0, 3.85, 6, 0.15);
	walls.addRect(0, 0, 0.15, 4);
	walls.addRect(5.85, 0, 0.15, 4);
	walls.addRect(3.2, 0, 0.12, 1.4);  // Trennwand mit Türöffnung
	walls.addRect(3.2, 2.3, 0.12, 1.7);
	QwtPlotShapeItem * floorPlan = new QwtPlotShapeItem;
	floorPlan->setShape(walls);
	floorPlan->setPen(QPen(Qt::NoPen));
	floorPlan->setBrush(QColor(70,70,70));
	floorPlan->setZ(5); // hinter das Spektrogramm (z-Wert 8)
	floorPlan->attach(plot);
	return plot;
}


// Konzentrationen über mehrere Größenordnungen, linear und logarithmisch
QWidget * createLogPlots() {
	QWidget * w = new QWidget;
	QGridLayout * lay = new QGridLayout(w);
	const QwtInterval range(1, 1000);
	QwtPlot * plot = createFieldPlot("linear", createRoomData(concentration, range),
									 createLinearConcentrationColorMap, "Konzentration [mg/m³]");
	lay->addWidget(plot, 0, 0);

	plot = createFieldPlot("logarithmisch", createRoomData(concentration, range),
						   createLogConcentrationColorMap, "Konzentration [mg/m³]");
	plot->setAxisScaleEngine(QwtPlot::yRight, new QwtLogScaleEngine); // Achse passend zur Farbtabelle
	lay->addWidget(plot, 0, 1);
	return w;
}


int main(int argc, char * argv[]) {
	QApplication a(argc, argv);

	QTabWidget w;
	w.addTab(createOverview(), "Übersicht");
	w.addTab(createLinearPlots(), "QwtLinearColorMap");
	w.addTab(createCyclicPlots(), "Zyklisch");
	w.addTab(createOverlayPlot(), "Transparent");
	w.addTab(createBrightnessStrips(), "Helligkeit");
	w.addTab(createDivergingPlots(), "Divergierend");
	w.addTab(createLogPlots(), "Logarithmisch");
	w.setWindowTitle("ColorMapGallery");
	w.resize(960, 480);
	w.show();

	return a.exec();
}
