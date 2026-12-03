// gEDA PCB footprint (.fp) import, as `Fritzing -geda <dir>` / the parts editor does it.
// AFL file-input target (afl-clang-fast++), not libFuzzer: GedaElementLexer::lex crashes on every
// file whose comment-stripped text is empty, and libFuzzer always executes the empty input first,
// so a libFuzzer build of this harness can never get past start-up.
#include "fuzz_common.h"
#include "svg/gedaelement2svg.h"
#include <cstdio>

int main(int argc, char **argv) {
	if (argc < 2) {
		fprintf(stderr, "usage: %s <file.fp>\n", argv[0]);
		return 2;
	}
	fz_init_app();
	const QString path = QString::fromLocal8Bit(argv[1]);
	for (bool allow : {false, true}) {
		GedaElement2Svg g;
		// the converter reports bad input by throwing a QString (FApplication catches it the same way)
		try { (void)g.convert(path, allow); } catch (const QString &) {}
	}
	return 0;
}
