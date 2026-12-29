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
#include <QPainter>
#include <QPainterPath>
#include <QTabWidget>

#include <cmath>

#include <QwtColorMap>
#include <QwtInterval>
#include <QwtLegend>
#include <QwtPlot>
#include <QwtPlotCurve>
#include <QwtPlotLayout>
#include <QwtPlotRescaler>
#include <QwtPlotShapeItem>
#include <QwtPlotSpectrogram>
#include <QwtPlotVectorField>
#include <QwtRasterData>
#include <QwtScaleWidget>
#include <QwtSymbol>
#include <QwtText>
#include <QwtVectorFieldArrow>
#include <QwtVectorFieldSample>
#include <QwtVectorFieldThinArrow>

// Kleiner, fetter Diagrammtitel
void setSmallTitle(QwtPlot * plot, const QString & title) {
	QwtText t(title);
	QFont f(plot->font());
	f.setPointSize(10);
	f.setBold(true);
	t.setFont(f);
	plot->setTitle(t);
}


// Beide Achsen erhalten den gleichen Maßstab, d.h. 1 Einheit in x ist genauso lang wie 1 Einheit in y.
// Die angegebenen Bereiche sind dabei immer vollständig sichtbar.
void setEqualAxisScales(QwtPlot * plot, const QwtInterval & xInterval, const QwtInterval & yInterval) {
	QwtPlotRescaler * rescaler = new QwtPlotRescaler(plot->canvas(), QwtPlot::xBottom, QwtPlotRescaler::Fitting);
	rescaler->setIntervalHint(QwtPlot::xBottom, xInterval);
	rescaler->setIntervalHint(QwtPlot::yLeft, yInterval);
	rescaler->setAspectRatio(QwtPlot::yRight, 0); // rechte Achse (Farblegende) nicht anpassen
}


// *** Beispiel 1: Umströmung eines Zylinders ***

// Windgeschwindigkeit in [m/s] bei Umströmung eines Zylinders mit Radius 1 m (Potentialströmung),
// die ungestörte Windgeschwindigkeit beträgt 2 m/s
QPointF windVelocity(double x, double y) {
	const double v0 = 2;
	const double r2 = x*x + y*y;
	return QPointF(v0*(1 - (x*x - y*y)/(r2*r2)), -v0*2*x*y/(r2*r2));
}


// Erzeugt die Datenpunkte auf einem regelmäßigen Raster mit der Schrittweite 6/n (n durch 3 teilbar)
QVector<QwtVectorFieldSample> windSamples(int n) {
	QVector<QwtVectorFieldSample> samples;
	const double step = 6.0/n;
	for (int i = 0; i <= n; ++i) {
		for (int j = 0; j <= 2*n/3; ++j) {
			const double x = -3 + i*step;
			const double y = -2 + j*step;
			if (x*x + y*y < 1 + 1e-6)
				continue; // im Zylinder gibt es keine Strömung
			const QPointF v = windVelocity(x, y);
			samples.append(QwtVectorFieldSample(x, y, v.x(), v.y()));
		}
	}
	return samples;
}


// Leeres Diagramm mit Zylinder
QwtPlot * createWindPlot(const QString & title,
						 const QwtInterval & xInterval = QwtInterval(-3.4, 3.4),
						 const QwtInterval & yInterval = QwtInterval(-2.4, 2.4))
{
	QwtPlot * plot = new QwtPlot;
	plot->setContentsMargins(8,8,8,8);
	plot->setMinimumSize(200, 150);
	plot->setCanvasBackground(Qt::white);
	if (!title.isEmpty())
		setSmallTitle(plot, title);
	// Achsen etwas größer als das Raster, damit die Pfeile am Rand nicht abgeschnitten werden
	setEqualAxisScales(plot, xInterval, yInterval);

	QPainterPath circle;
	circle.addEllipse(QPointF(0,0), 1, 1);
	QwtPlotShapeItem * cylinder = new QwtPlotShapeItem;
	cylinder->setShape(circle);
	cylinder->setPen(QColor(120,120,120), 1);
	cylinder->setBrush(QColor(220,220,220));
	cylinder->setRenderHint(QwtPlotItem::RenderAntialiased, true);
	cylinder->attach(plot);
	return plot;
}


QwtPlotVectorField * createWindField(int n) {
	QwtPlotVectorField * field = new QwtPlotVectorField("Windgeschwindigkeit");
	field->setRenderHint(QwtPlotItem::RenderAntialiased, true);
	field->setPen(QColor(0,40,180));
	field->setMagnitudeScaleFactor(6); // 1 m/s entspricht 6 Pixeln
	field->setSamples(windSamples(n));
	return field;
}


// Farbtabelle für die Beträge der Vektoren
QwtColorMap * createColorMap() {
	QwtLinearColorMap * colorMap = new QwtLinearColorMap(QColor(30,60,200), QColor(200,0,30));
	colorMap->addColorStop(0.5, QColor(0,160,120));
	colorMap->addColorStop(0.75, QColor(240,160,0));
	return colorMap;
}


QwtPlot * createSimplePlot() {
	QwtPlot * plot = createWindPlot(QString());
	plot->setAxisTitle(QwtPlot::xBottom, QwtText("x [m]"));
	plot->setAxisTitle(QwtPlot::yLeft, QwtText("y [m]"));
	createWindField(24)->attach(plot);
	return plot;
}


// Darstellung des Betrags als Länge und/oder Farbe
QWidget * createMagnitudePlots() {
	QWidget * w = new QWidget;
	QGridLayout * lay = new QGridLayout(w);

	// nur Länge (Standard)
	QwtPlot * plot = createWindPlot("Länge");
	createWindField(15)->attach(plot);
	lay->addWidget(plot, 0, 0);

	// Länge und Farbe
	plot = createWindPlot("Länge und Farbe");
	QwtPlotVectorField * field = createWindField(15);
	field->setColorMap(createColorMap()); // Vektorfeld wird Besitzer der Farbtabelle
	field->setMagnitudeMode(QwtPlotVectorField::MagnitudeAsColor, true);
	field->attach(plot);
	lay->addWidget(plot, 0, 1);

	// nur Farbe, alle Pfeile gleich lang
	plot = createWindPlot("Farbe, einheitliche Länge");
	field = createWindField(15);
	field->setColorMap(createColorMap());
	field->setMagnitudeMode(QwtPlotVectorField::MagnitudeAsColor, true);
	field->setMinArrowLength(12);
	field->setMaxArrowLength(12);
	field->attach(plot);
	lay->addWidget(plot, 1, 0);

	// MagnitudeAsLength ausgeschaltet: vom Pfeil bleibt nur die Spitze übrig
	plot = createWindPlot("Farbe, ohne MagnitudeAsLength");
	field = createWindField(15);
	field->setSymbol(new QwtVectorFieldArrow(5, 1));
	field->setColorMap(createColorMap());
	field->setMagnitudeMode(QwtPlotVectorField::MagnitudeAsColor, true);
	field->setMagnitudeMode(QwtPlotVectorField::MagnitudeAsLength, false);
	field->attach(plot);
	lay->addWidget(plot, 1, 1);
	return w;
}


// Farbige Pfeile mit Farblegende und Legendeneintrag
QwtPlot * createColorLegendPlot() {
	QwtPlot * plot = createWindPlot(QString());
	plot->setAxisTitle(QwtPlot::xBottom, QwtText("x [m]"));
	plot->setAxisTitle(QwtPlot::yLeft, QwtText("y [m]"));

	const QwtInterval range(0, 4); // Wertebereich der Farben in [m/s]
	QwtPlotVectorField * field = createWindField(24);
	field->setMagnitudeRange(range);
	field->setColorMap(createColorMap());
	field->setMagnitudeMode(QwtPlotVectorField::MagnitudeAsColor, true);
	field->setLegendIconSize(QSize(20,10));
	field->attach(plot);

	plot->setAxisVisible(QwtPlot::yRight, true);
	plot->setAxisScale(QwtPlot::yRight, range.minValue(), range.maxValue());
	plot->setAxisTitle(QwtPlot::yRight, QwtText("Geschwindigkeit [m/s]"));
	QwtScaleWidget * colorScale = plot->axisWidget(QwtPlot::yRight);
	colorScale->setColorBarEnabled(true);
	colorScale->setColorBarWidth(16);
	colorScale->setColorMap(range, createColorMap()); // eigenes Farbtabellenobjekt für das Widget
	plot->plotLayout()->setAlignCanvasToScales(true);

	plot->insertLegend(new QwtLegend, QwtPlot::BottomLegend);
	return plot;
}


// Lage der Pfeile bezogen auf den Datenpunkt
QWidget * createOriginPlots() {
	QWidget * w = new QWidget;
	QGridLayout * lay = new QGridLayout(w);
	const char * const titles[3] = {"OriginHead", "OriginCenter", "OriginTail"};
	const QwtPlotVectorField::IndicatorOrigin origins[3] = {
		QwtPlotVectorField::OriginHead, QwtPlotVectorField::OriginCenter, QwtPlotVectorField::OriginTail
	};
	for (int k = 0; k < 3; ++k) {
		QwtPlot * plot = new QwtPlot;
		plot->setMinimumSize(200, 150);
		plot->setCanvasBackground(Qt::white);
		setSmallTitle(plot, titles[k]);
		plot->setAxisScale(QwtPlot::xBottom, 0, 4, 1);
		plot->setAxisScale(QwtPlot::yLeft, 0, 4, 1);

		QVector<QwtVectorFieldSample> samples;
		QVector<QPointF> points;
		for (int i = 1; i <= 3; ++i) {
			for (int j = 1; j <= 3; ++j) {
				samples.append(QwtVectorFieldSample(i, j, 1, 0.5*(j - 2)));
				points.append(QPointF(i, j));
			}
		}
		QwtPlotVectorField * field = new QwtPlotVectorField;
		field->setRenderHint(QwtPlotItem::RenderAntialiased, true);
		field->setPen(QPen(QColor(0,40,180), 1.5));
		field->setMagnitudeScaleFactor(28);
		field->setIndicatorOrigin(origins[k]);
		field->setSamples(samples);
		field->attach(plot);

		// Datenpunkte zusätzlich als Kreise darstellen
		QwtPlotCurve * curve = new QwtPlotCurve;
		curve->setStyle(QwtPlotCurve::NoCurve);
		curve->setSymbol(new QwtSymbol(QwtSymbol::Ellipse, QColor(200,0,0), Qt::NoPen, QSize(6,6)));
		curve->setRenderHint(QwtPlotItem::RenderAntialiased, true);
		curve->setSamples(points);
		curve->attach(plot);
		lay->addWidget(plot, 0, k);
	}
	return w;
}


// Eigenes Symbol: schmales Dreieck, das nach vorne spitz zuläuft
class NeedleSymbol : public QwtVectorFieldSymbol {
public:
	void setLength(qreal length) override { m_length = length; }
	qreal length() const override { return m_length; }

	void paint(QPainter * painter) const override {
		// Spitze liegt bei 0,0 und zeigt nach rechts
		const qreal halfWidth = 0.15*m_length;
		const QPointF points[3] = {
			QPointF(0, 0), QPointF(-m_length, halfWidth), QPointF(-m_length, -halfWidth)
		};
		painter->drawConvexPolygon(points, 3);
	}

private:
	qreal m_length = 10;
};


QWidget * createSymbolPlots() {
	QWidget * w = new QWidget;
	QGridLayout * lay = new QGridLayout(w);
	const char * const titles[3] = {"QwtVectorFieldThinArrow", "QwtVectorFieldArrow", "NeedleSymbol"};
	for (int k = 0; k < 3; ++k) {
		QwtPlot * plot = createWindPlot(titles[k], QwtInterval(-2, 2), QwtInterval(0, 2.2)); // Ausschnitt oben
		QwtPlotVectorField * field = createWindField(15);
		field->setMagnitudeScaleFactor(8);
		field->setIndicatorOrigin(QwtPlotVectorField::OriginCenter);
		if (k == 1) {
			field->setSymbol(new QwtVectorFieldArrow(5, 1.5)); // Vektorfeld wird Besitzer des Symbols
			field->setPen(Qt::NoPen);
			field->setBrush(QColor(0,40,180));
		}
		else if (k == 2) {
			field->setSymbol(new NeedleSymbol);
			field->setPen(Qt::NoPen);
			field->setBrush(QColor(0,40,180));
		}
		field->attach(plot);
		lay->addWidget(plot, 0, k);
	}
	return w;
}


// Ausdünnen großer Datenmengen
QWidget * createFilterPlots() {
	QWidget * w = new QWidget;
	QGridLayout * lay = new QGridLayout(w);

	QwtPlot * plot = createWindPlot("alle Vektoren");
	createWindField(150)->attach(plot);
	lay->addWidget(plot, 0, 0);

	plot = createWindPlot("FilterVectors, Raster 20 x 20 Pixel");
	QwtPlotVectorField * field = createWindField(150);
	field->setRasterSize(QSizeF(20,20)); // in Pixeln
	field->setPaintAttribute(QwtPlotVectorField::FilterVectors, true);
	field->attach(plot);
	lay->addWidget(plot, 0, 1);
	return w;
}


// Wirbel mit einer kreisförmigen Stromlinie, bei gleicher und ungleicher Achsenskalierung
QWidget * createAspectRatioPlots() {
	QWidget * w = new QWidget;
	QGridLayout * lay = new QGridLayout(w);
	for (int k = 0; k < 2; ++k) {
		QwtPlot * plot = new QwtPlot;
		plot->setMinimumSize(200, 150);
		plot->setCanvasBackground(Qt::white);
		setSmallTitle(plot, k == 0 ? "gleicher Maßstab" : "unterschiedlicher Maßstab");

		QVector<QPointF> circle;
		QVector<QwtVectorFieldSample> samples;
		for (int i = 0; i <= 360; ++i) {
			const double phi = i*M_PI/180;
			circle.append(QPointF(std::cos(phi), std::sin(phi)));
			if (i % 30 == 0 && i < 360)
				samples.append(QwtVectorFieldSample(std::cos(phi), std::sin(phi), -std::sin(phi), std::cos(phi)));
		}
		QwtPlotCurve * curve = new QwtPlotCurve;
		curve->setPen(QColor(160,160,160), 1);
		curve->setRenderHint(QwtPlotItem::RenderAntialiased, true);
		curve->setSamples(circle);
		curve->attach(plot);

		QwtPlotVectorField * field = new QwtPlotVectorField;
		field->setRenderHint(QwtPlotItem::RenderAntialiased, true);
		field->setPen(QPen(QColor(0,40,180), 1.5));
		field->setMagnitudeScaleFactor(40);
		field->setIndicatorOrigin(QwtPlotVectorField::OriginTail);
		field->setSamples(samples);
		field->attach(plot);

		if (k == 0) {
			setEqualAxisScales(plot, QwtInterval(-1.5, 1.5), QwtInterval(-1.5, 1.5));
		}
		else {
			plot->setAxisScale(QwtPlot::xBottom, -1.5, 1.5);
			plot->setAxisScale(QwtPlot::yLeft, -3, 3);
		}
		lay->addWidget(plot, 0, k);
	}
	return w;
}


// *** Beispiel 2: Wärmeabgabe zweier Heizrohre in einer Betondecke ***

// Temperatur und Wärmestromdichte für zwei Heizrohre in 10 cm Tiefe, die Oberfläche (y=0) hat 20 °C.
// Koordinaten in [cm]
class HeatingPipes {
public:
	// Temperatur in [°C], NaN innerhalb der Rohre
	static double temperature(double x, double y) {
		double T = 20;
		for (double xPipe : {15.0, 45.0}) {
			const double r2 = (x - xPipe)*(x - xPipe) + (y + 10)*(y + 10);
			const double r2Mirror = (x - xPipe)*(x - xPipe) + (y - 10)*(y - 10);
			if (r2 < 1)
				return qQNaN();
			T += Q/(2*M_PI*LAMBDA)*0.5*std::log(r2Mirror/r2);
		}
		return T;
	}

	// Wärmestromdichte in [W/m2], q = -lambda*grad(T)
	static QPointF heatFlux(double x, double y) {
		QPointF q(0,0);
		for (double xPipe : {15.0, 45.0}) {
			const QPointF r(0.01*(x - xPipe), 0.01*(y + 10)); // in [m]
			const QPointF rMirror(0.01*(x - xPipe), 0.01*(y - 10));
			q += Q/(2*M_PI)*(r/QPointF::dotProduct(r, r) - rMirror/QPointF::dotProduct(rMirror, rMirror));
		}
		return q;
	}

private:
	static constexpr double Q = 50;     // Wärmeabgabe je Meter Rohr in [W/m]
	static constexpr double LAMBDA = 2; // Wärmeleitfähigkeit in [W/mK]
};


class TemperatureData : public QwtRasterData {
public:
	QwtInterval interval(Qt::Axis axis) const override {
		switch (axis) {
			case Qt::XAxis : return QwtInterval(0, 60);
			case Qt::YAxis : return QwtInterval(-30, 0);
			default        : return QwtInterval(20, 34);
		}
	}

	double value(double x, double y) const override {
		return HeatingPipes::temperature(x, y);
	}
};


// Pfeillänge wächst logarithmisch mit dem Betrag
class LogVectorField : public QwtPlotVectorField {
public:
	double arrowLength(double magnitude) const override {
		return QwtPlotVectorField::arrowLength(std::log10(1 + magnitude));
	}
};


QwtColorMap * createTemperatureColorMap() {
	QwtLinearColorMap * colorMap = new QwtLinearColorMap(QColor(225,235,250), QColor(215,70,40));
	colorMap->addColorStop(0.4, QColor(255,240,190));
	colorMap->addColorStop(0.7, QColor(250,180,100));
	return colorMap;
}


QwtPlot * createHeatFluxPlot(QwtPlotVectorField * field, const QString & title) {
	QwtPlot * plot = new QwtPlot;
	plot->setContentsMargins(8,8,8,8);
	plot->setMinimumSize(200, 150);
	setSmallTitle(plot, title);
	setEqualAxisScales(plot, QwtInterval(0, 60), QwtInterval(-30, 0));
	plot->setAxisTitle(QwtPlot::xBottom, QwtText("x [cm]"));
	plot->setAxisTitle(QwtPlot::yLeft, QwtText("y [cm]"));

	// Temperaturfeld im Hintergrund
	QwtPlotSpectrogram * spectro = new QwtPlotSpectrogram("Temperatur");
	spectro->setRenderThreadCount(0);
	spectro->setCachePolicy(QwtPlotRasterItem::PaintCache);
	spectro->setColorMap(createTemperatureColorMap());
	spectro->setData(new TemperatureData);
	spectro->attach(plot);

	// Farblegende
	const QwtInterval zInterval = spectro->data()->interval(Qt::ZAxis);
	plot->setAxisVisible(QwtPlot::yRight, true);
	plot->setAxisScale(QwtPlot::yRight, zInterval.minValue(), zInterval.maxValue());
	plot->setAxisTitle(QwtPlot::yRight, QwtText("Temperatur [°C]"));
	QwtScaleWidget * colorScale = plot->axisWidget(QwtPlot::yRight);
	colorScale->setColorBarEnabled(true);
	colorScale->setColorBarWidth(16);
	colorScale->setColorMap(zInterval, createTemperatureColorMap());
	plot->plotLayout()->setAlignCanvasToScales(true);

	// Wärmestromdichte als Vektorfeld
	QVector<QwtVectorFieldSample> samples;
	for (double x = 1.5; x < 60; x += 3) {
		for (double y = -29.5; y < 0; y += 3) {
			const QPointF q = HeatingPipes::heatFlux(x, y);
			samples.append(QwtVectorFieldSample(x, y, q.x(), q.y()));
		}
	}
	field->setTitle("Wärmestromdichte");
	field->setRenderHint(QwtPlotItem::RenderAntialiased, true);
	field->setIndicatorOrigin(QwtPlotVectorField::OriginCenter);
	field->setSamples(samples);
	field->attach(plot);
	return plot;
}


QWidget * createHeatFluxPlots() {
	QWidget * w = new QWidget;
	QGridLayout * lay = new QGridLayout(w);

	QwtPlotVectorField * field = new QwtPlotVectorField;
	field->setMagnitudeScaleFactor(0.1); // 100 W/m2 entsprechen 10 Pixeln
	field->setMaxArrowLength(24);
	lay->addWidget(createHeatFluxPlot(field, "linear, maximal 24 Pixel"), 0, 0);

	field = new LogVectorField;
	field->setMagnitudeScaleFactor(7); // zehnfacher Betrag = etwa 7 Pixel länger
	lay->addWidget(createHeatFluxPlot(field, "logarithmisch"), 1, 0);
	return w;
}


int main(int argc, char * argv[]) {
	QApplication a(argc, argv);

	QTabWidget w;
	w.addTab(createSimplePlot(), "Vektorfeld");
	w.addTab(createMagnitudePlots(), "Länge und Farbe");
	w.addTab(createColorLegendPlot(), "Farblegende");
	w.addTab(createOriginPlots(), "Bezugspunkt");
	w.addTab(createSymbolPlots(), "Symbole");
	w.addTab(createAspectRatioPlots(), "Achsenmaßstab");
	w.addTab(createFilterPlots(), "Ausdünnen");
	w.addTab(createHeatFluxPlots(), "Wärmestrom");
	w.setWindowTitle("VectorFieldGallery");
	w.resize(800, 640);
	w.show();

	return a.exec();
}
