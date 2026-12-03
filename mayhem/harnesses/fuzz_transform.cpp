// SVG transform attribute parsing (svgpp transform_list) via TextUtils.
#include "fuzz_common.h"
#include "utils/textutils.h"

extern "C" int LLVMFuzzerInitialize(int *, char ***) { fz_init_app(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	const QString t = QString::fromUtf8((const char *)data, (qsizetype)size);
	(void)TextUtils::transformStringToTransform(t);
	(void)TextUtils::getTransformFloats(t);
	return 0;
}
