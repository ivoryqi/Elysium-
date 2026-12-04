# WebP images

Qt reads WebP only if the host has its imageformats plugin. Modrinth serves most project logos as
WebP, so the launcher does not rely on that plugin: `launcher/ui/widgets/WebpFallback.cpp` loads an
image through Qt first and, for a WebP Qt cannot read, decodes it with the host's libwebp, opened
at run time (no libwebp headers or link step are needed to build). At startup one log line says
which path is active: "Qt can decode it", "decoding with the host libwebp instead", or
"unavailable ... WebP icons will show fallback tiles". With neither decoder present the image is
null and callers show their normal fallback tile; the build never fails over this.

Used so far by the mod browser row icons (`ResourceModel::getIcon`). Other image loads that read
downloaded files still use Qt directly and should move to `WebpFallback::load`.

ELYSIUM_NO_WEBP=1 skips both decoders so the no-decoder path can be tested on any host. A WebP icon
then shows a letter tile (`WebpFallback::letterTile`), the same tile the mod browser shows while an
icon is still loading.
