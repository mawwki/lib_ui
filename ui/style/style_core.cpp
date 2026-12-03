// This file is part of Desktop App Toolkit,
// a set of libraries for developing nice desktop applications.
//
// For license and copyright information please follow this link:
// https://github.com/desktop-app/legal/blob/master/LEGAL
//
#include "ui/style/style_core.h"

#include "ui/effects/animation_value.h"
#include "ui/painter.h"
#include "styles/style_basic.h"
#include "styles/palette.h"

#include <QtGui/QPainter>

#include <algorithm>
#include <cmath>

#include <rpl/event_stream.h>
#include <rpl/variable.h>

namespace style {
namespace internal {
namespace {

constexpr auto kMinContrastAlpha = 64;
constexpr auto kMinContrastDistance = 64 * 64 * 4;
constexpr auto kContrastDeltaL = 64;

auto PaletteChanges = rpl::event_stream<>();
auto PaletteVersion = 0;
auto ShortAnimationRunning = rpl::variable<bool>(false);
auto RunningShortAnimations = 0;

[[nodiscard]] std::vector<internal::ModuleBase*> &StyleModules() {
	static auto result = std::vector<internal::ModuleBase*>();
	return result;
}

void StartModules(int scale) {
	for (const auto module : StyleModules()) {
		module->start(scale);
	}
}

} // namespace

void registerModule(ModuleBase *module) {
	StyleModules().push_back(module);
}

void StartShortAnimation() {
	if (++RunningShortAnimations == 1) {
		ShortAnimationRunning = true;
	}
}

void StopShortAnimation() {
	if (--RunningShortAnimations == 0) {
		ShortAnimationRunning = false;
	}
}

bool Md3Enabled_ = false;
int Md3Groups_ = 0;
bool Md3Fill_ = false;
bool Md3Icons_ = true;
bool Md3Grouped_ = false;
bool Md3Floating_ = false;
bool Md3ExpressiveSurface_ = false;
QColor Md3Accent_ = QColor(166, 151, 156);

bool Md3(int mask) {
	return Md3Enabled_ && ((Md3Groups_ & mask) == mask);
}

bool Md3Fill() {
	return Md3Fill_;
}

bool Md3Icons() {
	return Md3Icons_;
}

} // namespace internal

void SetMd3(bool enabled, int groups, bool fill) {
	internal::Md3Enabled_ = enabled;
	internal::Md3Groups_ = groups;
	internal::Md3Fill_ = fill;
}

void SetMd3Icons(bool md3) {
	internal::Md3Icons_ = md3;
}

void SetMd3Grouped(bool grouped) {
	internal::Md3Grouped_ = grouped;
}

bool Md3Grouped() {
	return internal::Md3Grouped_;
}

void SetMd3Floating(bool floating) {
	internal::Md3Floating_ = floating;
}

bool Md3Floating() {
	return internal::Md3Floating_;
}

bool Md3Enabled() {
	return internal::Md3Enabled_;
}

bool Md3Group(int group) {
	return internal::Md3(1 << (group - 1));
}

void SetMd3Accent(const QColor &color) {
	if (color.isValid()) {
		internal::Md3Accent_ = color;
	}
}

QColor Md3Accent() {
	return internal::Md3Accent_;
}

void SetMd3ExpressiveSurface(bool enabled) {
	internal::Md3ExpressiveSurface_ = enabled;
}

bool Md3ExpressiveSurface() {
	return internal::Md3ExpressiveSurface_;
}

Md3Palette ComputeMd3Palette(const QColor &seed, bool dark) {
	const auto validSeed = seed.isValid() ? seed : QColor(166, 151, 156);
	const auto seedRgba = validSeed.rgba();
	struct CacheSlot {
		QRgb rgba = 0;
		bool valid = false;
		Md3Palette palette;
	};
	static CacheSlot cache[2];
	auto &slot = cache[dark ? 1 : 0];
	if (slot.valid && slot.rgba == seedRgba) {
		return slot.palette;
	}
	float h = 0.f, s = 0.f, l = 0.f, a = 1.f;
	validSeed.getHslF(&h, &s, &l, &a);
	if (h < 0.f) {
		h = 0.76f;
	}
	const auto wrapHue = [](float hue) -> float {
		auto v = std::fmod(hue, 1.f);
		return (v < 0.f) ? (v + 1.f) : v;
	};
	const auto hsl = [](float hh, float ss, float ll, float aa = 1.f) {
		return QColor::fromHslF(
			std::clamp(hh, 0.f, 1.f),
			std::clamp(ss, 0.f, 1.f),
			std::clamp(ll, 0.f, 1.f),
			std::clamp(aa, 0.f, 1.f));
	};

	const auto primarySat = std::clamp(s * 1.05f + 0.06f, 0.14f, 0.72f);
	const auto surfSat = std::clamp(s * 0.34f + 0.04f, 0.06f, 0.24f);
	const auto h2 = wrapHue(h + 18.f / 360.f);
	const auto h3 = wrapHue(h + 36.f / 360.f);

	Md3Palette pal;
	if (dark) {
		pal.surface = hsl(h, surfSat, 0.095f);
		pal.surfaceContainerLow = hsl(h, surfSat * 1.05f, 0.125f);
		pal.surfaceContainer = hsl(h, surfSat * 1.10f, 0.155f);
		pal.surfaceContainerHigh = hsl(h, surfSat * 1.15f, 0.195f);
		pal.surfaceContainerHighest = hsl(h, surfSat * 1.20f, 0.24f);
		pal.primary = hsl(h, std::clamp(primarySat * 1.15f, 0.20f, 0.78f), 0.76f);
		pal.onPrimary = hsl(h, primarySat * 0.55f, 0.14f);
		pal.primaryContainer = hsl(h, std::clamp(s * 0.80f + 0.08f, 0.14f, 0.52f), 0.27f);
		pal.onPrimaryContainer = hsl(h, std::min(primarySat, 0.55f), 0.93f);
		pal.secondary = hsl(h2, primarySat * 0.65f, 0.72f);
		pal.secondaryContainer = hsl(h2, std::clamp(s * 0.55f + 0.05f, 0.10f, 0.36f), 0.22f);
		pal.tertiary = hsl(h3, primarySat * 0.78f, 0.74f);
		pal.tertiaryContainer = hsl(h3, std::clamp(s * 0.65f + 0.06f, 0.12f, 0.42f), 0.24f);
		pal.outline = hsl(h, surfSat * 1.15f, 0.46f);
		pal.outlineVariant = hsl(h, surfSat * 1.10f, 0.34f, 0.40f);
	} else {
		pal.surface = hsl(h, std::clamp(surfSat * 1.10f, 0.08f, 0.32f), 0.965f);
		pal.surfaceContainerLow = hsl(h, std::clamp(surfSat * 1.18f, 0.10f, 0.36f), 0.94f);
		pal.surfaceContainer = hsl(h, std::clamp(surfSat * 1.24f, 0.12f, 0.40f), 0.912f);
		pal.surfaceContainerHigh = hsl(h, std::clamp(surfSat * 1.30f, 0.14f, 0.44f), 0.88f);
		pal.surfaceContainerHighest = hsl(h, std::clamp(surfSat * 1.36f, 0.16f, 0.48f), 0.845f);
		pal.primary = hsl(h, std::clamp(primarySat * 1.12f, 0.22f, 0.76f), 0.44f);
		pal.onPrimary = QColor(255, 255, 255);
		pal.primaryContainer = hsl(h, std::clamp(s * 0.85f + 0.10f, 0.16f, 0.58f), 0.87f);
		pal.onPrimaryContainer = hsl(h, primarySat * 0.75f, 0.16f);
		pal.secondary = hsl(h2, primarySat * 0.60f, 0.46f);
		pal.secondaryContainer = hsl(h2, std::clamp(s * 0.60f + 0.08f, 0.12f, 0.44f), 0.89f);
		pal.tertiary = hsl(h3, primarySat * 0.72f, 0.46f);
		pal.tertiaryContainer = hsl(h3, std::clamp(s * 0.68f + 0.08f, 0.14f, 0.48f), 0.88f);
		pal.outline = hsl(h, surfSat * 1.15f, 0.52f);
		pal.outlineVariant = hsl(h, surfSat * 1.20f, 0.68f, 0.40f);
	}
	slot.rgba = seedRgba;
	slot.palette = pal;
	slot.valid = true;
	return pal;
}

Md3Palette CurrentMd3Palette(bool dark) {
	return ComputeMd3Palette(internal::Md3Accent_, dark);
}

void StartManager(int scale) {
	internal::RegisterFontFamily("Open Sans");
	internal::StartModules(scale);
}

void StopManager() {
	internal::DestroyFonts();
	internal::DestroyIcons();
}

rpl::producer<> PaletteChanged() {
	return internal::PaletteChanges.events();
}

int PaletteVersion() {
	return internal::PaletteVersion;
}

void NotifyPaletteChanged() {
	++internal::PaletteVersion;
	internal::PaletteChanges.fire({});
}

rpl::producer<bool> ShortAnimationPlaying() {
	return internal::ShortAnimationRunning.value();
}

void colorizeImage(
		const QImage &src,
		const QColor &color,
		not_null<QImage*> outResult,
		QRect srcRect,
		QPoint dstPoint,
		bool useAlpha) {
	// In background_box ColorizePattern we use the fact that
	// colorizeImage takes only first byte of the mask, so it
	// could be used for wallpaper patterns, which have values
	// in ranges (0, 0, 0, 0) to (0, 0, 0, 255) (only 'alpha').
	if (srcRect.isNull()) {
		srcRect = src.rect();
	} else {
		Assert(src.rect().contains(srcRect));
	}
	auto width = srcRect.width();
	auto height = srcRect.height();
	Assert(outResult->rect().contains(QRect(dstPoint, srcRect.size())));
	outResult->detach();

	auto pattern = anim::shifted(color);

	constexpr auto resultIntsPerPixel = 1;
	auto resultIntsPerLine = (outResult->bytesPerLine() >> 2);
	auto resultIntsAdded = resultIntsPerLine - width * resultIntsPerPixel;
	auto resultInts = reinterpret_cast<uint32*>(outResult->bits())
		+ (dstPoint.y() * resultIntsPerLine)
		+ (dstPoint.x() * resultIntsPerPixel);
	Assert(resultIntsAdded >= 0);
	Assert(outResult->depth()
		== static_cast<int>((resultIntsPerPixel * sizeof(uint32)) << 3));
	Assert(outResult->bytesPerLine() == (resultIntsPerLine << 2));

	auto maskBytesPerPixel = (src.depth() >> 3);
	auto maskBytesPerLine = src.bytesPerLine();
	auto maskBytesAdded = maskBytesPerLine - width * maskBytesPerPixel;
	auto maskBytes = src.constBits()
		+ (srcRect.y() * maskBytesPerLine)
		+ (srcRect.x() * maskBytesPerPixel)
		+ (useAlpha ? 3 : 0);
	Assert(maskBytesAdded >= 0);
	Assert(src.depth() == (maskBytesPerPixel << 3));
	for (int y = 0; y != height; ++y) {
		for (int x = 0; x != width; ++x) {
			auto maskOpacity = static_cast<anim::ShiftedMultiplier>(*maskBytes) + 1;
			*resultInts = anim::unshifted(pattern * maskOpacity);
			maskBytes += maskBytesPerPixel;
			resultInts += resultIntsPerPixel;
		}
		maskBytes += maskBytesAdded;
		resultInts += resultIntsAdded;
	}

	outResult->setDevicePixelRatio(src.devicePixelRatio());
}

QImage TransparentPlaceholder() {
	const auto size = st::transparentPlaceholderSize * DevicePixelRatio();
	auto result = QImage(
		2 * size, 2 * size,
		QImage::Format_ARGB32_Premultiplied);
	result.fill(st::mediaviewTransparentBg->c);
	{
		QPainter p(&result);
		p.fillRect(0, size, size, size, st::mediaviewTransparentFg);
		p.fillRect(size, 0, size, size, st::mediaviewTransparentFg);
	}
	result.setDevicePixelRatio(DevicePixelRatio());
	return result;
}

namespace internal {

QImage createCircleMask(int size, QColor bg, QColor fg) {
	int realSize = size * DevicePixelRatio();
	auto result = QImage(realSize, realSize, QImage::Format::Format_Grayscale8);
	{
		QPainter p(&result);
		PainterHighQualityEnabler hq(p);

		p.fillRect(0, 0, realSize, realSize, bg);
		p.setPen(Qt::NoPen);
		p.setBrush(fg);
		p.drawEllipse(0, 0, realSize, realSize);
	}
	result.setDevicePixelRatio(DevicePixelRatio());
	return result;
}

[[nodiscard]] bool GoodForContrast(const QColor &c1, const QColor &c2) {
	auto r1 = 0;
	auto g1 = 0;
	auto b1 = 0;
	auto r2 = 0;
	auto g2 = 0;
	auto b2 = 0;
	c1.getRgb(&r1, &g1, &b1);
	c2.getRgb(&r2, &g2, &b2);
	const auto rMean = (r1 + r2) / 2;
	const auto r = r1 - r2;
	const auto g = g1 - g2;
	const auto b = b1 - b2;
	const auto distance = (((512 + rMean) * r * r) >> 8)
		+ (4 * g * g)
		+ (((767 - rMean) * b * b) >> 8);
	return (distance > kMinContrastDistance);
}

QColor EnsureContrast(const QColor &over, const QColor &under) {
	auto overH = 0;
	auto overS = 0;
	auto overL = 0;
	auto overA = 0;
	auto underH = 0;
	auto underS = 0;
	auto underL = 0;
	over.getHsl(&overH, &overS, &overL, &overA);
	under.getHsl(&underH, &underS, &underL);
	const auto good = GoodForContrast(over, under);
	if (overA >= kMinContrastAlpha && good) {
		return over;
	}
	const auto newA = std::max(overA, kMinContrastAlpha);
	const auto newL = (overL > underL && overL + kContrastDeltaL <= 255)
		? (overL + kContrastDeltaL)
		: (overL < underL && overL - kContrastDeltaL >= 0)
		? (overL - kContrastDeltaL)
		: (underL > 128)
		? (underL - kContrastDeltaL)
		: (underL + kContrastDeltaL);
	return QColor::fromHsl(overH, overS, newL, newA).toRgb();
}

void EnsureContrast(ColorData &over, const ColorData &under) {
	const auto good = EnsureContrast(over.c, under.c);
	if (over.c != good) {
		over.c = good;
		over.p = QPen(good);
		over.b = QBrush(good);
	}
}

} // namespace internal
} // namespace style
