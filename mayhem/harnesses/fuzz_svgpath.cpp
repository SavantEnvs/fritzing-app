// SVG path "d" attribute grammar (SVGPathLexer/SVGPathParser/SVGPathRunner via SvgFileSplitter).
#include "fuzz_common.h"
#include "svg/svgfilesplitter.h"

extern "C" int LLVMFuzzerInitialize(int *, char ***) { fz_init_app(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	const QString d = QString::fromUtf8((const char *)data, (qsizetype)size);
	SvgFileSplitter s;
	(void)s.simpleParsePath(d);
	return 0;
}
