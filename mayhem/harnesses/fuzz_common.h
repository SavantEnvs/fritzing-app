// Shared setup for the fritzing-app fuzz harnesses (mayhem/ layer, not upstream code).
#pragma once
#include <QApplication>
#include <QByteArray>
#include <QFile>
#include <QString>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unistd.h>
#include "debugdialog.h"

// Fritzing's SVG/gerber/text-metric code uses QFont/QPainterPath, which need a QGuiApplication.
// It is created once, offscreen, and holds no per-input state.
static inline void fz_init_app() {
	setenv("QT_QPA_PLATFORM", "offscreen", 0);
	setenv("LANG", "C.UTF-8", 0);
	static int argc = 1;
	static char arg0[] = "fritzing-fuzz";
	static char *argv[] = {arg0, nullptr};
	static QApplication *app = new QApplication(argc, argv);
	(void)app;
	DebugDialog::setEnabled(false);
}

// The converters take a file name; write the input to a fresh scratch file under $TMPDIR
// (deleted again by the caller via fz_unlink). suffix keeps the extension the CLI expects.
static inline std::string fz_write_temp(const uint8_t *data, size_t size, const char *suffix) {
	const char *tmp = getenv("TMPDIR");
	if (!tmp || !*tmp) tmp = "/tmp";
	std::string path = std::string(tmp) + "/fzfuzzXXXXXX" + suffix;
	std::string buf = path;
	int fd = mkstemps(&buf[0], (int)strlen(suffix));
	if (fd < 0) abort();
	size_t off = 0;
	while (off < size) {
		ssize_t n = write(fd, data + off, size - off);
		if (n <= 0) abort();
		off += (size_t)n;
	}
	close(fd);
	return buf;
}
