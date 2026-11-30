// This file is part of Desktop App Toolkit,
// a set of libraries for developing nice desktop applications.
//
// For license and copyright information please follow this link:
// https://github.com/desktop-app/legal/blob/master/LEGAL
//
#pragma once

#include "ui/style/style_core_scale.h"
#include "ui/style/style_core_types.h"
#include "ui/style/style_core_direction.h"

#include <rpl/producer.h>

namespace style {
namespace internal {

// Objects of derived classes are created in global scope.
// They call [un]registerModule() in [de|con]structor.
class ModuleBase {
public:
	virtual void start(int scale) = 0;

	virtual ~ModuleBase() = default;

};

void registerModule(ModuleBase *module);

[[nodiscard]] QColor EnsureContrast(const QColor &over, const QColor &under);
void EnsureContrast(ColorData &over, const ColorData &under);

void StartShortAnimation();
void StopShortAnimation();

[[nodiscard]] bool Md3(int mask);
[[nodiscard]] bool Md3Fill();
[[nodiscard]] bool Md3Icons();

} // namespace internal

void SetMd3(bool enabled, int groups, bool fill);
[[nodiscard]] bool Md3Enabled();
void SetMd3Icons(bool md3);
void SetMd3Grouped(bool grouped);
[[nodiscard]] bool Md3Grouped();
void SetMd3Floating(bool floating);
[[nodiscard]] bool Md3Floating();
[[nodiscard]] bool Md3Group(int group);

struct Md3Palette {
	QColor surface;
	QColor surfaceContainerLow;
	QColor surfaceContainer;
	QColor surfaceContainerHigh;
	QColor surfaceContainerHighest;
	QColor primary;
	QColor onPrimary;
	QColor primaryContainer;
	QColor onPrimaryContainer;
	QColor secondary;
	QColor secondaryContainer;
	QColor tertiary;
	QColor tertiaryContainer;
	QColor outline;
	QColor outlineVariant;
};

void SetMd3Accent(const QColor &color);
[[nodiscard]] QColor Md3Accent();
void SetMd3ExpressiveSurface(bool enabled);
[[nodiscard]] bool Md3ExpressiveSurface();
[[nodiscard]] Md3Palette ComputeMd3Palette(const QColor &seed, bool dark);
[[nodiscard]] Md3Palette CurrentMd3Palette(bool dark);

void StartManager(int scale);
void StopManager();

[[nodiscard]] rpl::producer<> PaletteChanged();
[[nodiscard]] int PaletteVersion();
void NotifyPaletteChanged();

[[nodiscard]] rpl::producer<bool> ShortAnimationPlaying();

// *outResult must be r.width() x r.height(), ARGB32_Premultiplied.
// QRect(0, 0, src.width(), src.height()) must contain r.
void colorizeImage(
	const QImage &src,
	const QColor &color,
	not_null<QImage*> outResult,
	QRect srcRect = QRect(),
	QPoint dstPoint = QPoint(0, 0),
	bool useAlpha = false);

[[nodiscard]] inline QImage colorizeImage(
		const QImage &src,
		const QColor &color,
		QRect srcRect = QRect()) {
	if (srcRect.isNull()) {
		srcRect = src.rect();
	}
	auto result = QImage(
		srcRect.size(),
		QImage::Format_ARGB32_Premultiplied);
	colorizeImage(src, color, &result, srcRect);
	return result;
}

[[nodiscard]] inline QImage colorizeImage(
		const QImage &src,
		const color &color,
		QRect srcRect = QRect()) {
	return colorizeImage(src, color->c, srcRect);
}

[[nodiscard]] QImage TransparentPlaceholder();

namespace internal {

QImage createCircleMask(int size, QColor bg, QColor fg);

} // namespace internal

inline QImage createCircleMask(int size) {
	return internal::createCircleMask(size, QColor(0, 0, 0), QColor(255, 255, 255));
}

inline QImage createInvertedCircleMask(int size) {
	return internal::createCircleMask(size, QColor(255, 255, 255), QColor(0, 0, 0));
}

} // namespace style
