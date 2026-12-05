// (Stage 190) The renderer's key from one translation unit (ui_impl.hpp's renderer_key): the generated header
// (native/cmake/renderer_key.cmake, Stage 86) changes with every edit of a file a supply's picture is rendered by,
// and every screen unit included it.
#include "ui_impl.hpp"

#include "lab/renderer_key.hpp"

namespace lab {
inline namespace ui_impl {

const char *renderer_key() {
	return RENDERER_KEY;
}

} // namespace ui_impl
} // namespace lab
