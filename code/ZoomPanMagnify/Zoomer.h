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

#ifndef ZOOMER_H
#define ZOOMER_H

#include <qwt_plot_zoomer.h>

/*! Zoomer mit angepasster Maus-/Tastenbelegung, eigener Koordinatenanzeige
	und einer Funktion zum Abgleich des Zoom-Stacks nach dem Verschieben.
*/
class Zoomer : public QwtPlotZoomer {
	Q_OBJECT
public:
	Zoomer(QwtAxisId xAxis, QwtAxisId yAxis, QWidget * canvas);

	/*! Einheiten für die Koordinatenanzeige. */
	QString m_xUnit;
	QString m_yUnit;

public slots:
	/*! Übernimmt die aktuellen Achsenskalen in den aktuellen Eintrag des Zoom-Stacks.
		Wird nach dem Verschieben mit dem Panner bzw. Vergrößern mit dem Magnifier aufgerufen.
	*/
	void syncWithScales();

protected:
	QwtText trackerTextF(const QPointF & pos) const override;
};

#endif // ZOOMER_H
