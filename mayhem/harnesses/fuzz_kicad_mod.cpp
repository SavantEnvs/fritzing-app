// KiCad footprint library (.mod) import, as `Fritzing -kicad <dir>` does it.
#include "fuzz_common.h"
#include "svg/kicadmodule2svg.h"

extern "C" int LLVMFuzzerInitialize(int *, char ***) { fz_init_app(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	std::string path = fz_write_temp(data, size, ".mod");
	QString qpath = QString::fromStdString(path);
	const QStringList modules = KicadModule2Svg::listModules(qpath);
	int n = 0;
	for (const QString &m : modules) {
		if (++n > 8) break;
		KicadModule2Svg k;
		try { (void)k.convert(qpath, m, false); } catch (const QString &) {}
	}
	unlink(path.c_str());
	return 0;
}
