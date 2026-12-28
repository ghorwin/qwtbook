TARGET   = TextMathML
QT       += core gui widgets xml
CONFIG   += c++11

win32 {
	# Pfad zu den Qwt Headerdateien hinzufügen
	INCLUDEPATH += C:/qwt-6.3.0/include
	CONFIG(debug, debug|release) {
		QWTLIB = qwtd
	}
	else {
		QWTLIB = qwt
	}
	# Linkerpfad
	LIBS += -LC://qwt-6.3.0/lib -l$$QWTLIB
}
else {
	# Pfad zu den Qwt Headerdateien hinzufügen
	INCLUDEPATH += /usr/local/qwt-6.3.0/include/ /usr/local/qwt-6.3.0-qt-6.10.3/include/
	# Linkerpfad, unter Linux wird standardmäßig nur die release-Version der Lib gebaut und installiert
	LIBS += -L/usr/local/qwt-6.3.0/lib -L/usr/local/qwt-6.3.0-qt-6.10.3/lib -lqwt
}


# Die MathML-Text-Engine gehört nicht mehr zu Qwt. Die Quelltexte von
# https://github.com/uwerat/qwt-mml-dev müssen in das Unterverzeichnis
# qwt-mml-dev geklont/kopiert werden:
#
#   git clone https://github.com/uwerat/qwt-mml-dev.git
#
!exists($$PWD/qwt-mml-dev/qwt_mathml_text_engine.cpp) {
	error("qwt-mml-dev fehlt, bitte zuerst https://github.com/uwerat/qwt-mml-dev in das Projektverzeichnis klonen.")
}

INCLUDEPATH += $$PWD/qwt-mml-dev

SOURCES += \
	main.cpp \
	qwt-mml-dev/qwt_mathml_text_engine.cpp \
	qwt-mml-dev/qwt_mml_document.cpp \
	qwt-mml-dev/qwt_mml_entity_table.cpp

HEADERS += \
	qwt-mml-dev/qwt_mathml_text_engine.h \
	qwt-mml-dev/qwt_mml_document.h \
	qwt-mml-dev/qwt_mml_entity_table.h
