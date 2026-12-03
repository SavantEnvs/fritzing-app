// Build-side definition of the one FSvgRenderer constant the converters use; linking the real
// fsvgrenderer.cpp would drag in the whole GUI item model.
#include "fsvgrenderer.h"
QString FSvgRenderer::NonConnectorName("nonconn");
