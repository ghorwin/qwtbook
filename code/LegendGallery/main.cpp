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
#include <QLayout>
#include <QLocale>
#include <QTabWidget>

#include <cmath>

#include <QwtLegend>
#include <QwtLegendData>
#include <QwtLegendLabel>
#include <QwtPlot>
#include <QwtPlotCurve>
#include <QwtPlotGrid>
#include <QwtPlotLegendItem>
#include <QwtPlotZoneItem>
#include <QwtText>

#include <qwt_graphic.h>

// Legende mit größeren Abständen zwischen den Einträgen sowie zwischen Icon und Text
class SpacedLegend : public QwtLegend {
protected:
	QWidget * createWidget(const QwtLegendData & data) const override {
		// Basisklasse erstellt das QwtLegendLabel und verbindet dessen Signale
		QWidget * w = QwtLegend::createWidget(data);
		QwtLegendLabel * label = qobject_cast<QwtLegendLabel*>(w);
		if (label != nullptr) {
			label->setMargin(5);  // Rand um den Eintrag
			label->setSpacing(5); // Abstand zwischen Icon und Text
		}
		return w;
	}
};


// Kurve, die in der Legende zusätzlich den Wertebereich der Daten anzeigt
class RangeCurve : public QwtPlotCurve {
public:
	explicit RangeCurve(const QString & title) : QwtPlotCurve(title) {}

	QList<QwtLegendData> legendData() const override {
		QList<QwtLegendData> entries = QwtPlotCurve::legendData();
		if (dataSize() == 0)
			return entries;

		const QLocale locale(QLocale::German);
		QwtText text = entries[0].title();
		text.setText(QString("<b>%1</b><br>%2 bis %3 °C")
					 .arg(title().text(), locale.toString(minYValue(), 'f', 1), locale.toString(maxYValue(), 'f', 1)),
					 QwtText::RichText);
		entries[0].setValue(QwtLegendData::TitleRole, QVariant::fromValue(text));
		return entries;
	}
};


// Bereich mit Farbfeld in der Legende (QwtPlotZoneItem hat von Haus aus kein Icon)
class LegendZoneItem : public QwtPlotZoneItem {
public:
	QwtGraphic legendIcon(int, const QSizeF & size) const override {
		return defaultIcon(brush(), size);
	}
};


// Leeres Diagramm mit einheitlichen Grundeinstellungen
QwtPlot * createPlot(const QString & title = QString()) {
	QwtPlot * plot = new QwtPlot;
	plot->setContentsMargins(8,8,8,8);
	plot->setCanvasBackground(Qt::white);
	plot->setAxisScale(QwtPlot::xBottom, 0, 24, 6);
	plot->setAxisScale(QwtPlot::yLeft, 0, 60, 20);
	if (!title.isEmpty()) {
		QwtText plotTitle(title);
		QFont titleFont(qApp->font());
		titleFont.setPointSize(10);
		titleFont.setBold(true);
		plotTitle.setFont(titleFont);
		plot->setTitle(plotTitle);
	}
	QwtPlotGrid * grid = new QwtPlotGrid;
	grid->setMajorPen(QColor(200,200,200), 0, Qt::DotLine);
	grid->attach(plot);
	return plot;
}


// Tagesgang mit Mittelwert, Amplitude und Zeitpunkt des Maximums
void setDailyProfile(QwtPlotCurve * curve, double mean, double amplitude, double maxHour) {
	QVector<double> x, y;
	for (double t = 0; t <= 24.01; t += 0.25) {
		x.append(t);
		y.append(mean + amplitude*std::cos((t - maxHour)/24*2*std::acos(-1.0)));
	}
	curve->setSamples(x, y);
}


void addCurve(QwtPlot * plot, QwtPlotCurve * curve, const QColor & color, double mean, double amplitude, double maxHour) {
	curve->setPen(color, 2);
	curve->setRenderHint(QwtPlotItem::RenderAntialiased, true);
	curve->setLegendAttribute(QwtPlotCurve::LegendShowLine, true);
	curve->setLegendIconSize(QSize(20,10));
	setDailyProfile(curve, mean, amplitude, maxHour);
	curve->attach(plot);
}


// Temperaturen einer Heizungsanlage
void addTemperatureCurves(QwtPlot * plot) {
	addCurve(plot, new QwtPlotCurve("Vorlauf"), QColor(200,30,30), 48, 6, 6);
	addCurve(plot, new QwtPlotCurve("Rücklauf"), QColor(230,140,0), 36, 4, 7);
	addCurve(plot, new QwtPlotCurve("Raumluft"), QColor(0,130,60), 21, 1.5, 17);
	addCurve(plot, new QwtPlotCurve("Außenluft"), QColor(0,90,170), 8, 5, 15);
}


// Innenliegende Legende mit halbtransparentem Hintergrund
QwtPlotLegendItem * createLegendItem() {
	QwtPlotLegendItem * legendItem = new QwtPlotLegendItem;
	legendItem->setRenderHint(QwtPlotItem::RenderAntialiased, true); // für abgerundete Ecken
	legendItem->setAlignmentInCanvas(Qt::AlignTop | Qt::AlignRight);
	legendItem->setMaxColumns(1);
	legendItem->setBackgroundBrush(QColor(255,255,255,220));
	legendItem->setBorderPen(QColor(150,150,150));
	legendItem->setBorderRadius(4);
	legendItem->setMargin(4);
	return legendItem;
}


// Ordnet Diagramme gleich groß in einem Raster an
QWidget * createGrid(const QVector<QwtPlot*> & plots, int columns) {
	QWidget * w = new QWidget;
	QGridLayout * lay = new QGridLayout(w);
	for (int i = 0; i < plots.count(); ++i) {
		plots[i]->replot(); // Skalen berechnen, davon hängt die Mindestgröße ab
		lay->addWidget(plots[i], i/columns, i%columns);
		lay->setColumnStretch(i%columns, 1);
	}
	return w;
}


// Beide Legendenarten im Vergleich
QWidget * createTypesWidget() {
	QwtPlot * outside = createPlot("QwtLegend");
	addTemperatureCurves(outside);
	outside->insertLegend(new QwtLegend, QwtPlot::RightLegend);

	QwtPlot * inside = createPlot("QwtPlotLegendItem");
	addTemperatureCurves(inside);
	inside->setAxisScale(QwtPlot::yLeft, 0, 120, 20); // Platz für die Legende
	createLegendItem()->attach(inside);

	return createGrid(QVector<QwtPlot*>{outside, inside}, 2);
}


// Die vier Positionen der außenseitigen Legende
QWidget * createPositionsWidget() {
	const QwtPlot::LegendPosition positions[4] = {
		QwtPlot::LeftLegend, QwtPlot::RightLegend, QwtPlot::TopLegend, QwtPlot::BottomLegend
	};
	const char * const names[4] = {"LeftLegend", "RightLegend", "TopLegend", "BottomLegend"};

	QVector<QwtPlot*> plots;
	for (int i = 0; i < 4; ++i) {
		QwtPlot * plot = createPlot(names[i]);
		addTemperatureCurves(plot);
		plot->insertLegend(new QwtLegend, positions[i]);
		plots.append(plot);
	}
	return createGrid(plots, 2);
}


// Spaltenzahl und Ausrichtung bei einer Legende unter dem Diagramm
QWidget * createColumnsWidget() {
	QwtPlot * standard = createPlot("Standard");
	addTemperatureCurves(standard);
	standard->insertLegend(new QwtLegend, QwtPlot::BottomLegend);

	QwtPlot * custom = createPlot("2 Spalten, linksbündig");
	addTemperatureCurves(custom);
	QwtLegend * legend = new QwtLegend;
	custom->insertLegend(legend, QwtPlot::BottomLegend);
	legend->setMaxColumns(2); // erst nach insertLegend()
	legend->contentsWidget()->layout()->setAlignment(Qt::AlignLeft | Qt::AlignTop);

	return createGrid(QVector<QwtPlot*>{standard, custom}, 2);
}


// Schrift, Rahmen und Abstände der Einträge
QWidget * createSpacingWidget() {
	QwtPlot * standard = createPlot("Standard");
	addTemperatureCurves(standard);
	standard->insertLegend(new QwtLegend, QwtPlot::RightLegend);

	QwtPlot * custom = createPlot("Angepasst");
	addTemperatureCurves(custom);
	QwtLegend * legend = new SpacedLegend;
	QFont legendFont(qApp->font());
	legendFont.setPointSize(8);
	legend->setFont(legendFont);
	legend->setFrameStyle(QFrame::Box | QFrame::Plain);
	legend->contentsWidget()->layout()->setSpacing(0);
	custom->insertLegend(legend, QwtPlot::RightLegend);

	return createGrid(QVector<QwtPlot*>{standard, custom}, 2);
}


// Blendet ein Zeichenelement ein oder aus und passt die Textfarbe in der Legende an
void setItemVisible(QwtPlotItem * item, bool visible) {
	item->setVisible(visible);
	QwtText title = item->title();
	title.setColor(visible ? Qt::black : Qt::gray);
	item->setTitle(title); // aktualisiert auch die Legende
	item->plot()->replot();
}


// Diagramm mit Legendeneinträgen, die sich wie Umschaltknöpfe verhalten
QwtPlot * createCheckablePlot() {
	QwtPlot * plot = createPlot("Checkable");
	addTemperatureCurves(plot);

	QwtLegend * legend = new QwtLegend;
	legend->setDefaultItemMode(QwtLegendData::Checkable); // vor insertLegend()
	plot->insertLegend(legend, QwtPlot::RightLegend);

	// Anfangs sind alle Kurven sichtbar, also alle Einträge einschalten
	for (QwtPlotItem * item : plot->itemList()) {
		QWidget * w = legend->legendWidget(plot->itemToInfo(item));
		QwtLegendLabel * label = qobject_cast<QwtLegendLabel*>(w);
		if (label != nullptr)
			label->setChecked(item->isVisible()); // sendet kein Signal
	}

	QObject::connect(legend, &QwtLegend::checked, plot, [plot](const QVariant & itemInfo, bool on) {
		plot->infoToItem(itemInfo)->setVisible(on);
		plot->replot();
	});
	return plot;
}


// Diagramm mit anklickbaren Einträgen, ausgeblendete Kurven erscheinen in grauer Schrift
QwtPlot * createClickablePlot() {
	QwtPlot * plot = createPlot("Clickable");
	addTemperatureCurves(plot);

	QwtLegend * legend = new QwtLegend;
	legend->setDefaultItemMode(QwtLegendData::Clickable);
	plot->insertLegend(legend, QwtPlot::RightLegend);

	QObject::connect(legend, &QwtLegend::clicked, plot, [plot](const QVariant & itemInfo) {
		QwtPlotItem * item = plot->infoToItem(itemInfo);
		setItemVisible(item, !item->isVisible());
	});
	return plot;
}


QWidget * createInteractiveWidget() {
	QwtPlot * checkable = createCheckablePlot();
	QwtPlot * clickable = createClickablePlot();

	// Kurve "Rücklauf" in beiden Diagrammen ausblenden
	QwtPlotItem * item = checkable->itemList(QwtPlotItem::Rtti_PlotCurve)[1];
	QwtLegend * legend = qobject_cast<QwtLegend*>(checkable->legend());
	qobject_cast<QwtLegendLabel*>(legend->legendWidget(checkable->itemToInfo(item)))->setChecked(false);
	item->setVisible(false);
	setItemVisible(clickable->itemList(QwtPlotItem::Rtti_PlotCurve)[1], false);
	return createGrid(QVector<QwtPlot*>{checkable, clickable}, 2);
}


// Hintergrund für die gesamte Legende oder für jeden Eintrag, dazu ein Bereich mit eigenem Icon
QWidget * createBackgroundWidget() {
	QVector<QwtPlot*> plots;
	for (int i = 0; i < 2; ++i) {
		QwtPlot * plot = createPlot(i == 0 ? "LegendBackground" : "ItemBackground");
		plot->setAxisScale(QwtPlot::yLeft, 0, 100, 20); // Platz für die Legende
		addTemperatureCurves(plot);

		LegendZoneItem * comfort = new LegendZoneItem;
		comfort->setTitle("Komfortbereich");
		comfort->setOrientation(Qt::Horizontal);
		comfort->setInterval(20, 26);
		comfort->setPen(QPen(Qt::NoPen));
		comfort->setBrush(QColor(150,215,150));
		comfort->setLegendIconSize(QSize(20,10));
		comfort->setItemAttribute(QwtPlotItem::Legend, true);
		comfort->attach(plot);

		QwtPlotLegendItem * legendItem = createLegendItem();
		legendItem->setAlignmentInCanvas(Qt::AlignTop | Qt::AlignHCenter);
		legendItem->setMaxColumns(2);
		if (i == 1) {
			legendItem->setBackgroundMode(QwtPlotLegendItem::ItemBackground);
			legendItem->setBackgroundBrush(QColor(235,240,248));
			legendItem->setMargin(0);
			legendItem->setSpacing(4);
		}
		legendItem->attach(plot);
		plots.append(plot);
	}
	return createGrid(plots, 2);
}


// Legende mit zusätzlichen Informationen zu jeder Kurve
QwtPlot * createRangePlot() {
	QwtPlot * plot = createPlot();
	plot->setAxisTitle(QwtPlot::xBottom, QwtText("Uhrzeit [h]"));
	plot->setAxisTitle(QwtPlot::yLeft, QwtText("Temperatur [°C]"));
	addCurve(plot, new RangeCurve("Vorlauf"), QColor(200,30,30), 48, 6, 6);
	addCurve(plot, new RangeCurve("Rücklauf"), QColor(230,140,0), 36, 4, 7);
	addCurve(plot, new RangeCurve("Raumluft"), QColor(0,130,60), 21, 1.5, 17);
	addCurve(plot, new RangeCurve("Außenluft"), QColor(0,90,170), 8, 5, 15);
	plot->insertLegend(new SpacedLegend, QwtPlot::RightLegend);
	return plot;
}


int main(int argc, char * argv[]) {
	QApplication a(argc, argv);

	QTabWidget w;
	w.addTab(createTypesWidget(), "Legendenarten");
	w.addTab(createPositionsWidget(), "Positionen");
	w.addTab(createColumnsWidget(), "Spalten");
	w.addTab(createSpacingWidget(), "Abstände");
	w.addTab(createInteractiveWidget(), "Interaktiv");
	w.addTab(createBackgroundWidget(), "Innenliegend");
	w.addTab(createRangePlot(), "Eigene Einträge");
	w.setWindowTitle("LegendGallery");
	w.resize(820, 560);
	w.show();

	return a.exec();
}
