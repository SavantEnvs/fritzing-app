// .fzp part-definition XML: FzpInfo parse/validate (part loader pre-check) and the TextUtils
// fzp helpers used when importing a part.
#include "fuzz_common.h"
#include "model/fzpinfo.h"
#include "utils/textutils.h"

extern "C" int LLVMFuzzerInitialize(int *, char ***) { fz_init_app(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	std::string path = fz_write_temp(data, size, ".fzp");
	QString qpath = QString::fromStdString(path);
	{
		// same sequence as MainWindow::validatePartInfo
		FzpInfo info(qpath);
		try {
			info.parse();
			if (!info.hasAnyErrors()) info.validate();
		} catch (const QString &) {}
		(void)info.getSummaryText();
		(void)info.getDetailsText();
	}
	(void)TextUtils::parseForModuleID(QString::fromUtf8((const char *)data, (qsizetype)size));
	(void)TextUtils::parseFileForViewImages(qpath);
	unlink(path.c_str());
	return 0;
}
