// SvgFileSplitter: split/normalize/shift/painterPath plus the static restyling helpers
// that run over every part SVG Fritzing loads.
#include "fuzz_common.h"
#include "svg/svgfilesplitter.h"

extern "C" int LLVMFuzzerInitialize(int *, char ***) { fz_init_app(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	QByteArray bytes((const char *)data, (qsizetype)size);
	QString svg = QString::fromUtf8(bytes);
	{
		SvgFileSplitter s;
		QString copy = svg;
		if (s.splitString(copy, "copper0")) {
			double factor = 0;
			s.normalize(1000, "copper0", false, factor);
			(void)s.shift(1.5, -2.5, "copper0", true);
			(void)s.painterPath(1000, "copper0");
		}
	}
	QByteArray out;
	SvgFileSplitter::changeStrokeWidth(svg, 1.0, false, true, out);
	QString color("#ff0000");
	QStringList exceptions{"black"};
	out.clear();
	SvgFileSplitter::changeColors(svg, color, exceptions, out);
	(void)SvgFileSplitter::hideText2(bytes);
	bool hasText = false;
	(void)SvgFileSplitter::showText2(bytes, hasText);
	return 0;
}
