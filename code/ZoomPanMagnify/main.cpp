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
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QSpinBox>
#include <QLabel>

#include "Plot.h"

int main(int argc, char *argv[]) {
	QApplication a(argc, argv);

	QWidget w;
	w.setWindowTitle("Zoomen, Verschieben und Vergrößern");

	Plot * plot = new Plot;

	QPushButton * backBtn = new QPushButton("Zurück");
	QPushButton * forwardBtn = new QPushButton("Vor");
	QPushButton * allBtn = new QPushButton("Alles anzeigen");
	QSpinBox * daysBox = new QSpinBox;
	daysBox->setRange(1, 14);
	daysBox->setValue(3);
	daysBox->setSuffix(" Tage");
	QPushButton * dataBtn = new QPushButton("Neue Daten");

	QHBoxLayout * btnLay = new QHBoxLayout;
	btnLay->addWidget(backBtn);
	btnLay->addWidget(forwardBtn);
	btnLay->addWidget(allBtn);
	btnLay->addStretch(1);
	btnLay->addWidget(daysBox);
	btnLay->addWidget(dataBtn);

	QVBoxLayout * lay = new QVBoxLayout(&w);
	lay->addLayout(btnLay);
	lay->addWidget(plot);
	lay->addWidget(new QLabel("Linke Maustaste: Zoomen, Rechte Maustaste: zurück (Strg: Basis, Umschalt: vor)\n"
							  "Mittlere Maustaste: Verschieben, Mausrad: Vergrößern um die Mausposition"));

	QObject::connect(backBtn, &QPushButton::clicked, plot, &Plot::zoomBack);
	QObject::connect(forwardBtn, &QPushButton::clicked, plot, &Plot::zoomForward);
	QObject::connect(allBtn, &QPushButton::clicked, plot, &Plot::showAll);
	QObject::connect(dataBtn, &QPushButton::clicked, [plot, daysBox]() {
		plot->generateData(daysBox->value());
	});

	w.resize(800, 550);
	w.show();
	return a.exec();
}
