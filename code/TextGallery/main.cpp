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
#include <QLinearGradient>
#include <QLocale>
#include <QPen>
#include <QTabWidget>

#include <cmath>

#include <QwtLegend>
#include <QwtPlot>
#include <QwtPlotCurve>
#include <QwtPlotGrid>
#include <QwtPlotTextLabel>
#include <QwtText>
#include <QwtTextLabel>

#include "FormulaTextEngine.h"

const double PI = 3.14159265358979;

// Raumlufttemperatur über einen Sommertag (Beispieldaten)
double roomTemperature(double t) {
	return 24 + 3.5*std::sin((t - 9)/24*2*PI);
}

// Solare Einstrahlung, Sonne scheint zwischen 6 und 20 Uhr (Beispieldaten)
double solarRadiation(double t) {
	if (t < 6 || t > 20)
		return 0;
	return 800*std::sin(PI*(t - 6)/14);
}


// Diagramm mit Rich-Text in Titel, Achsentiteln, Legende und einem Textlabel
QwtPlot * createRichTextPlot() {
	QwtPlot * plot = new QwtPlot;
	plot->setContentsMargins(8,8,8,8);
	plot->setCanvasBackground(Qt::white);

	// Titel mit kleinerem, grauen Untertitel in der zweiten Zeile
	plot->setTitle(QwtText("Sommertag im Südzimmer<br>"
						   "<span style=\"font-size:9pt; font-weight:normal; color:#707070\">"
						   "Simulierte Raumlufttemperatur und Einstrahlung</span>", QwtText::RichText));

	// Fußzeile rechtsbündig, kursiv und grau
	QwtText footer("Quelle: Beispieldaten");
	QFont footerFont(plot->font());
	footerFont.setPointSize(8);
	footerFont.setItalic(true);
	footer.setFont(footerFont);
	footer.setColor(Qt::darkGray);
	footer.setRenderFlags(Qt::AlignRight | Qt::AlignVCenter);
	plot->setFooter(footer);

	// Achsentitel mit tiefgestellten und hochgestellten Zeichen
	plot->enableAxis(QwtPlot::yRight);
	plot->setAxisTitle(QwtPlot::xBottom, QwtText("Uhrzeit [h]"));
	plot->setAxisTitle(QwtPlot::yLeft, QwtText("&theta;<sub>i</sub> [°C]", QwtText::RichText));
	plot->setAxisTitle(QwtPlot::yRight, QwtText("q<sub>sol</sub> [W/m<sup>2</sup>]", QwtText::RichText));
	plot->setAxisScale(QwtPlot::xBottom, 0, 24, 3);
	plot->setAxisScale(QwtPlot::yLeft, 18, 30);
	plot->setAxisScale(QwtPlot::yRight, 0, 1000);

	QwtPlotGrid * grid = new QwtPlotGrid;
	grid->setMajorPen(QColor(220,220,220), 1, Qt::DotLine);
	grid->attach(plot);

	QVector<double> t, theta, q;
	for (int i = 0; i <= 240; ++i) {
		t.append(i*0.1);
		theta.append(roomTemperature(i*0.1));
		q.append(solarRadiation(i*0.1));
	}

	// Kurventitel als Rich-Text, erscheinen so auch in der Legende
	QwtPlotCurve * radiation = new QwtPlotCurve(QwtText("q<sub>sol</sub>", QwtText::RichText));
	radiation->setPen(QColor(230,150,0), 2);
	radiation->setBrush(QColor(255,200,80,60));
	radiation->setRenderHint(QwtPlotItem::RenderAntialiased, true);
	radiation->setSamples(t, q);
	radiation->setYAxis(QwtPlot::yRight);
	radiation->attach(plot);

	QwtPlotCurve * temperature = new QwtPlotCurve(QwtText("&theta;<sub>i</sub>", QwtText::RichText));
	temperature->setPen(QColor(200,0,0), 2);
	temperature->setRenderHint(QwtPlotItem::RenderAntialiased, true);
	temperature->setSamples(t, theta);
	temperature->attach(plot);

	plot->insertLegend(new QwtLegend, QwtPlot::BottomLegend);

	// Infobox oben links auf der Zeichenfläche
	QLocale loc(QLocale::German);
	// Die Tabelle mit cellpadding sorgt für etwas Abstand zwischen Text und Rahmen
	QwtText info(QString("<table cellpadding=\"4\"><tr><td><b>Tagesmaximum</b><br>"
						 "&theta;<sub>i,max</sub> = %1 °C um %2 Uhr</td></tr></table>")
				 .arg(loc.toString(roomTemperature(15), 'f', 1)).arg(15), QwtText::RichText);
	info.setRenderFlags(Qt::AlignLeft | Qt::AlignTop);
	info.setBackgroundBrush(QColor(255,255,255,220));
	info.setBorderPen(QPen(QColor(160,160,160), 1));
	info.setBorderRadius(4);
	QwtPlotTextLabel * infoLabel = new QwtPlotTextLabel;
	infoLabel->setText(info);
	infoLabel->setMargin(10); // Abstand zum Rand der Zeichenfläche
	infoLabel->attach(plot);

	return plot;
}


// Erzeugt ein QwtTextLabel samt Beschriftung darunter
QWidget * textExample(const QwtText & text, const QString & caption) {
	QWidget * w = new QWidget;
	QVBoxLayout * lay = new QVBoxLayout(w);
	lay->setContentsMargins(0,0,0,0);
	QwtTextLabel * label = new QwtTextLabel(text);
	label->setMinimumSize(200, 70);
	lay->addWidget(label, 1);
	QLabel * captionLabel = new QLabel(caption);
	captionLabel->setAlignment(Qt::AlignHCenter);
	QFont f(captionLabel->font());
	f.setFamily("Monospace");
	f.setPointSize(8);
	captionLabel->setFont(f);
	lay->addWidget(captionLabel);
	return w;
}


// Übersicht über die Formatierungsmöglichkeiten von QwtText
QWidget * createFormattingOverview() {
	QWidget * w = new QWidget;
	w->setAutoFillBackground(true);
	QPalette pal(w->palette());
	pal.setColor(QPalette::Window, Qt::white);
	w->setPalette(pal);
	QGridLayout * lay = new QGridLayout(w);
	lay->setSpacing(16);

	// 1. Standard: Font und Farbe vom Widget
	QwtText plain("Standard");
	lay->addWidget(textExample(plain, "QwtText(\"Standard\")"), 0, 0);

	// 2. Eigener Font und eigene Farbe
	QwtText colored("Font und Farbe");
	colored.setFont(QFont("Serif", 14, QFont::Bold));
	colored.setColor(QColor(0,90,170));
	lay->addWidget(textExample(colored, "setFont(), setColor()"), 0, 1);

	// 3. Hintergrund
	QwtText background("Hintergrund");
	background.setBackgroundBrush(QColor(255,235,170));
	lay->addWidget(textExample(background, "setBackgroundBrush()"), 0, 2);

	// 4. Rahmen
	QwtText border("Rahmen");
	border.setBorderPen(QPen(QColor(0,130,60), 2));
	lay->addWidget(textExample(border, "setBorderPen()"), 1, 0);

	// 5. Abgerundeter Rahmen mit Hintergrund
	QwtText rounded("Abgerundet");
	rounded.setColor(Qt::white);
	rounded.setBackgroundBrush(QColor(0,130,60));
	rounded.setBorderPen(QPen(QColor(0,80,40), 1));
	rounded.setBorderRadius(10);
	lay->addWidget(textExample(rounded, "setBorderRadius(10)"), 1, 1);

	// 6. Farbverlauf als Hintergrund
	QwtText gradient("Farbverlauf");
	QLinearGradient grad(0, 0, 0, 70);
	grad.setColorAt(0, QColor(220,235,255));
	grad.setColorAt(1, QColor(120,170,230));
	gradient.setBackgroundBrush(grad);
	lay->addWidget(textExample(gradient, "setBackgroundBrush(QLinearGradient)"), 1, 2);

	// 7. Rich-Text
	QwtText rich("<b>fett</b>, <i>kursiv</i>, <u>unterstr.</u><br>"
				 "x<sup>2</sup>, H<sub>2</sub>O, "
				 "<span style=\"color:#c00000\">rot</span>, "
				 "<span style=\"font-size:14pt\">groß</span>", QwtText::RichText);
	lay->addWidget(textExample(rich, "QwtText::RichText"), 2, 0);

	// 8. Mehrzeiliger Text, linksbündig oben
	QwtText multiLine("Erste Zeile\nZweite Zeile\nDritte Zeile");
	multiLine.setRenderFlags(Qt::AlignLeft | Qt::AlignTop);
	multiLine.setBorderPen(QPen(Qt::gray, 1, Qt::DashLine));
	lay->addWidget(textExample(multiLine, "setRenderFlags(AlignLeft|AlignTop)"), 2, 1);

	// 9. Automatischer Zeilenumbruch
	QwtText wrapped("Dieser lange Text wird automatisch an Wortgrenzen umgebrochen.");
	wrapped.setRenderFlags(Qt::AlignCenter | Qt::TextWordWrap);
	wrapped.setBorderPen(QPen(Qt::gray, 1, Qt::DashLine));
	lay->addWidget(textExample(wrapped, "AlignCenter | TextWordWrap"), 2, 2);

	return w;
}


// Diagramm mit Achsen- und Kurventiteln in der eigenen Formel-Syntax
QwtPlot * createFormulaPlot() {
	QwtPlot * plot = new QwtPlot;
	plot->setContentsMargins(8,8,8,8);
	plot->setCanvasBackground(Qt::white);
	plot->setTitle(QwtText("Wärmestrom durch eine Wand: q = U_{Wand} (\\theta_i - \\theta_e)", FormulaText));
	plot->setAxisTitle(QwtPlot::xBottom, QwtText("\\theta_i - \\theta_e [K]", FormulaText));
	plot->setAxisTitle(QwtPlot::yLeft, QwtText("q [W/m^2]", FormulaText));
	plot->setAxisScale(QwtPlot::xBottom, 0, 30);
	plot->setAxisScale(QwtPlot::yLeft, 0, 40);

	QwtPlotGrid * grid = new QwtPlotGrid;
	grid->setMajorPen(QColor(220,220,220), 1, Qt::DotLine);
	grid->attach(plot);

	const double U[3] = {1.2, 0.6, 0.24};
	const char * const titles[3] = {"U_1 = 1,2 W/(m^2K)", "U_2 = 0,6 W/(m^2K)", "U_3 = 0,24 W/(m^2K)"};
	const QColor colors[3] = {QColor(200,0,0), QColor(230,150,0), QColor(0,130,60)};
	for (int i = 0; i < 3; ++i) {
		QwtPlotCurve * curve = new QwtPlotCurve(QwtText(titles[i], FormulaText));
		curve->setPen(colors[i], 2);
		curve->setSamples(QVector<double>() << 0 << 30, QVector<double>() << 0 << 30*U[i]);
		curve->setRenderHint(QwtPlotItem::RenderAntialiased, true);
		curve->attach(plot);
	}
	plot->insertLegend(new QwtLegend, QwtPlot::RightLegend);
	return plot;
}


int main(int argc, char * argv[]) {
	QApplication a(argc, argv);

	// eigene Text-Engine registrieren, QwtText übernimmt das Objekt
	QwtText::setTextEngine(FormulaText, new FormulaTextEngine);

	QTabWidget w;
	w.addTab(createRichTextPlot(), "Rich-Text im Diagramm");
	w.addTab(createFormattingOverview(), "Formatierung");
	w.addTab(createFormulaPlot(), "Eigene Text-Engine");
	w.setWindowTitle("TextGallery");
	w.resize(760, 560);
	w.show();

	return a.exec();
}
