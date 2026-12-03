// KiCad schematic symbol library (.lib) import, as `Fritzing -kicadschematic <dir>` does it.
#include "fuzz_common.h"
#include "svg/kicadschematic2svg.h"

extern "C" int LLVMFuzzerInitialize(int *, char ***) { fz_init_app(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	std::string path = fz_write_temp(data, size, ".lib");
	QString qpath = QString::fromStdString(path);
	const QStringList defs = KicadSchematic2Svg::listDefs(qpath);
	int n = 0;
	for (const QString &d : defs) {
		if (++n > 8) break;
		KicadSchematic2Svg k;
		try { (void)k.convert(qpath, d); } catch (const QString &) {}
	}
	unlink(path.c_str());
	return 0;
}
