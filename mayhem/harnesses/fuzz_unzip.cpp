// .fzz/.fzpz/.fzbz bundle extraction: FolderUtils::unzipTo, which every sketch/part/bin bundle
// open goes through (QuaZip + Fritzing's own entry-name/path handling).
//
// FolderUtils::unzipTo opens dirToDecompress + "/" + entryName with the entry name unchanged, so
// an entry named "../x" is written outside the extraction dir (an upstream zip-slip; the
// sanitizers never flag it). To keep each input's writes inside a dir this harness removes, it
// extracts into a per-input root with FZ_UNZIP_DEPTH nested levels below it,
//   $TMPDIR/fzroot.XXXXXX/d/d/.../d   (FZ_UNZIP_DEPTH times "d")
// and removes the whole fzroot.* after every input. An entry with up to FZ_UNZIP_DEPTH leading
// "../" lands inside fzroot.* and is removed with it. Remaining limit: an entry with more than
// FZ_UNZIP_DEPTH leading "../" still escapes to $TMPDIR or above and is not cleaned up (an entry
// like "d/../../x" cannot escape further, since the kernel needs every named component to exist).
#include "fuzz_common.h"
#include "utils/folderutils.h"
#include "utils/fmessagebox.h"
#include <QDir>
#include <sys/stat.h>

#define FZ_UNZIP_DEPTH 32

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
	fz_init_app();
	FMessageBox::BlockMessages = true;  // no modal dialogs in a headless run
	return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
	const char *tmp = getenv("TMPDIR");
	std::string root = std::string(tmp && *tmp ? tmp : "/tmp") + "/fzroot.XXXXXX";
	if (!mkdtemp(&root[0])) abort();
	std::string dir = root;
	for (int i = 0; i < FZ_UNZIP_DEPTH; i++) {
		dir += "/d";
		if (mkdir(dir.c_str(), 0700) != 0) abort();
	}
	std::string zip = fz_write_temp(data, size, ".fzz");
	QString error;
	(void)FolderUtils::unzipTo(QString::fromStdString(zip), QString::fromStdString(dir), error);
	// the whole per-input root (extraction dir and everything up to FZ_UNZIP_DEPTH "../" above
	// it) is removed again, so nothing carries over to the next input
	QDir(QString::fromStdString(root)).removeRecursively();
	unlink(zip.c_str());
	return 0;
}
