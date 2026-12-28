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
#include <QPalette>

#include <cmath>

#include <QwtPlot>
#include <QwtPlotCurve>
#include <QwtText>

#include "qwt_mathml_text_engine.h"

int main(int argc, char * argv[]) {
	QApplication a(argc, argv);

	// MathML-Engine registrieren, QwtText übernimmt das Objekt
	QwtText::setTextEngine(QwtText::MathMLText, new QwtMathMLTextEngine);

	QwtPlot plot;
	plot.setContentsMargins(8,8,8,8);
	plot.setCanvasBackground(Qt::white);
	// weißer Hintergrund, da der MathML-Renderer Teile der Formel weiß hinterlegt
	plot.setAutoFillBackground(true);
	QPalette pal(plot.palette());
	pal.setColor(QPalette::Window, Qt::white);
	plot.setPalette(pal);

	// f(t) = θ₀ e^(-t/τ)
	QwtText title(
		"<math><mi>f</mi><mo>(</mo><mi>t</mi><mo>)</mo><mo>=</mo>"
		"<msub><mi>θ</mi><mn>0</mn></msub>"
		"<msup><mi>e</mi><mrow><mo>−</mo><mi>t</mi><mo>/</mo><mi>τ</mi></mrow></msup>"
		"</math>", QwtText::MathMLText);
	title.setFont(QFont("Sans", 18)); // nur die Schriftgröße wird verwendet
	plot.setTitle(title);
	plot.setAxisTitle(QwtPlot::xBottom,
					  QwtText("<math><mi>t</mi><mo>/</mo><mi>τ</mi></math>", QwtText::MathMLText));

	QVector<double> x, y;
	for (int i = 0; i <= 100; ++i) {
		x << i*0.05;
		y << std::exp(-i*0.05);
	}
	QwtPlotCurve * curve = new QwtPlotCurve;
	curve->setPen(QColor(0,40,180), 2);
	curve->setRenderHint(QwtPlotItem::RenderAntialiased, true);
	curve->setSamples(x, y);
	curve->attach(&plot);

	plot.setWindowTitle("TextMathML");
	plot.resize(600, 380);
	plot.show();
	return a.exec();
}
