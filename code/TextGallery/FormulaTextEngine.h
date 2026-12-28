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

#ifndef FormulaTextEngineH
#define FormulaTextEngineH

#include <QwtText>
#include <QwtTextEngine>

/*! Textformat-Kennung für die eigene Engine.
	Formate ab QwtText::OtherFormat werden von Qwt selbst nicht verwendet.
*/
const QwtText::TextFormat FormulaText = QwtText::OtherFormat;

/*! Text-Engine für eine stark vereinfachte TeX-ähnliche Formelsyntax:

	- x_i bzw. x_{max} -> tiefgestellt
	- m^2 bzw. e^{-t/\tau} -> hochgestellt
	- \alpha, \theta, \Delta, ... -> griechische Buchstaben

	Der Text wird in Qt-Rich-Text umgewandelt und dann von der
	QwtRichTextEngine gezeichnet.
*/
class FormulaTextEngine : public QwtRichTextEngine {
public:
	double heightForWidth(const QFont & font, int flags,
						  const QString & text, double width) const override;
	QSizeF textSize(const QFont & font, int flags, const QString & text) const override;
	void draw(QPainter * painter, const QRectF & rect, int flags, const QString & text) const override;

	/*! Wird bei QwtText::AutoText aufgerufen. Wir liefern immer false, damit die
		Engine nur verwendet wird, wenn FormulaText explizit angegeben ist.
	*/
	bool mightRender(const QString &) const override { return false; }

	/*! Wandelt die Formelsyntax in Rich-Text um. */
	static QString toRichText(const QString & formula);
};

#endif // FormulaTextEngineH
