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

#include "FormulaTextEngine.h"

#include <QMap>

double FormulaTextEngine::heightForWidth(const QFont & font, int flags,
										 const QString & text, double width) const
{
	return QwtRichTextEngine::heightForWidth(font, flags, toRichText(text), width);
}


QSizeF FormulaTextEngine::textSize(const QFont & font, int flags, const QString & text) const {
	return QwtRichTextEngine::textSize(font, flags, toRichText(text));
}


void FormulaTextEngine::draw(QPainter * painter, const QRectF & rect, int flags, const QString & text) const {
	QwtRichTextEngine::draw(painter, rect, flags, toRichText(text));
}


// Liest ab Position pos ein einzelnes Zeichen oder eine Gruppe {...} und verschiebt pos dahinter
static QString readArgument(const QString & formula, int & pos) {
	if (pos >= formula.size())
		return QString();
	if (formula[pos] != '{')
		return QString(formula[pos++]);
	int depth = 0;
	int start = pos + 1;
	for (; pos < formula.size(); ++pos) {
		if (formula[pos] == '{')
			++depth;
		else if (formula[pos] == '}' && --depth == 0)
			break;
	}
	QString arg = formula.mid(start, pos - start);
	++pos; // schließende Klammer überspringen
	return arg;
}


QString FormulaTextEngine::toRichText(const QString & formula) {
	static QMap<QString, QChar> greek;
	if (greek.isEmpty()) {
		greek["alpha"] = QChar(0x03B1);
		greek["beta"] = QChar(0x03B2);
		greek["gamma"] = QChar(0x03B3);
		greek["delta"] = QChar(0x03B4);
		greek["Delta"] = QChar(0x0394);
		greek["epsilon"] = QChar(0x03B5);
		greek["eta"] = QChar(0x03B7);
		greek["theta"] = QChar(0x03B8);
		greek["lambda"] = QChar(0x03BB);
		greek["mu"] = QChar(0x03BC);
		greek["pi"] = QChar(0x03C0);
		greek["rho"] = QChar(0x03C1);
		greek["sigma"] = QChar(0x03C3);
		greek["tau"] = QChar(0x03C4);
		greek["phi"] = QChar(0x03C6);
		greek["Phi"] = QChar(0x03A6);
		greek["omega"] = QChar(0x03C9);
		greek["Omega"] = QChar(0x03A9);
	}

	QString result;
	int pos = 0;
	while (pos < formula.size()) {
		const QChar c = formula[pos];
		if (c == '_' || c == '^') {
			++pos;
			const QString tag = (c == '_') ? "sub" : "sup";
			result += "<" + tag + ">" + toRichText(readArgument(formula, pos)) + "</" + tag + ">";
		}
		else if (c == '\\') {
			// Befehlsname besteht aus Buchstaben
			int end = pos + 1;
			while (end < formula.size() && formula[end].isLetter())
				++end;
			const QString name = formula.mid(pos + 1, end - pos - 1);
			if (greek.contains(name))
				result += greek[name];
			else
				result += formula.mid(pos, end - pos).toHtmlEscaped(); // unbekannt, unverändert
			pos = end;
		}
		else {
			// Sonderzeichen wie < > & müssen für Rich-Text maskiert werden
			result += QString(c).toHtmlEscaped();
			++pos;
		}
	}
	return result;
}
