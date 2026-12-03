// TextUtils SVG import clean-up pipeline (run on every SVG imported into a part).
#include "fuzz_common.h"
#include "utils/textutils.h"
#include <QRectF>

extern "C" int LLVMFuzzerInitialize(int *, char ***) { fz_init_app(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	const QString svg = QString::fromUtf8((const char *)data, (qsizetype)size);
	{ QString s = svg; TextUtils::fixMuch(s, true); }
	{ QString s = svg; TextUtils::fixInternalUnits(s); }
	{ QString s = svg; TextUtils::cleanSodipodi(s); }
	{ QString s = svg; TextUtils::fixPixelDimensionsIn(s); }
	{ QRectF vb; (void)TextUtils::parseForWidthAndHeight(svg, vb, true); }
	(void)TextUtils::expandAndFill(svg, "black", 2);
	(void)TextUtils::mergeSvg(svg, svg, "", false);
	(void)TextUtils::killXMLNS(svg);
	(void)TextUtils::svgNSOnly(svg);
	return 0;
}
