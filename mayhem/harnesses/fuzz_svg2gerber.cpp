// SVG -> Gerber conversion (SVG2gerber::convert), the path every part/board SVG takes on gerber export.
#include "fuzz_common.h"
#include "svg/svg2gerber.h"
#include <QSizeF>

extern "C" int LLVMFuzzerInitialize(int *, char ***) { fz_init_app(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	if (size < 1) return -1;
	// first byte picks the layer purpose and sidedness; the rest is the SVG document
	SVG2gerber::ForWhy forWhy = (SVG2gerber::ForWhy)((data[0] & 0x7) % 6);
	bool doubleSided = data[0] & 0x8;
	QString svg = QString::fromUtf8((const char *)data + 1, (qsizetype)(size - 1));
	SVG2gerber g;
	try {
		g.convert(svg, doubleSided, "copper0", forWhy, QSizeF(1000, 1000));
		(void)g.getGerber();
	} catch (const QString &) {}
	return 0;
}
