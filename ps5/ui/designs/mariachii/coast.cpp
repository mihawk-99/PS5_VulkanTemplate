/*
 * PS5 Vulkan Template - the afternoon crossing, a panorama for the sailing covers.
 *
 * Copyright (C) 2026 Mihawk
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "visuals.hpp"

#include <cmath>
#include <initializer_list>

namespace ps5ui::maria {
namespace {

void shape(DrawList &list, uint32_t color, std::initializer_list<float> points)
{
	list.polygon(points.begin(), (int)points.size() / 2, Color::rgb(color));
}

void sailboat(DrawList &list, float x, float y, float scale, float time)
{
	const Color foam = Color::rgb(0xfff9cf), wood = Color::rgb(0x103354);
	list.push_transform(scale, 0, 0, x + 15 * scale * std::sin(time * 0.25f), y + 2 * scale * std::sin(time * 1.7f));
	for (int i = 0; i < 13; i++) {
		const float dx = 11 * std::sin(time * 2 + i * 1.9f);
		list.line(dx - 64 + 4 * i, i * 6, dx + 57 - 3 * i, i * 6, 4, (i % 3 ? foam : wood).with_alpha(0.34f));
	}
	list.line(0, -9, 0, -189, 3, wood);
	shape(list, 0xff5843, { 0,-189, -33,-184, 0,-177 });
	shape(list, 0xfff8dc, { -4,-175, -4,-36, -89,-24, -85,-43, -68,-81, -43,-120 });
	shape(list, 0xffbd70, { -4,-175, -59,-75, -89,-24, -85,-43, -68,-81, -43,-120 });
	shape(list, 0xff6540, { 4,-160, 39,-106, 64,-57, 72,-30, 14,-37 });
	shape(list, 0xffad62, { 4,-160, 39,-106, 64,-57, 72,-30, 50,-57 });
	shape(list, 0xf9f3cf, { 11,-75, 55,-74, 59,-66, 12,-67 });
	shape(list, 0xffdfa2, { -44,-11, -35,-24, 7,-24, 22,-12 });
	list.line(-29, -19, -9, -19, 4, wood);
	shape(list, 0x113454, { -87,-15, 15,-13, 91,-21, 65,0, -67,0 });
	list.line(16, -13, 91, -21, 3, foam);
	list.line(-133, 0, 83, 0, 3, foam);
	list.pop_transform();
}

void cypress(DrawList &list, float x, float y, float height)
{
	list.push_transform(height / 100, 0, 0, x, y);
	shape(list, 0x063d46, { -3,0, -3,-12, -10,-22, -12,-38, -8,-69, 0,-100, 7,-79, 12,-41, 9,-20, 3,-12, 3,0 });
	shape(list, 0x23826b, { -10,-22, -12,-38, -8,-69, 0,-100, -2,-62, -7,-52, -5,-50 });
	list.pop_transform();
}

void villa(DrawList &list, float x, float roof, float scale, int style)
{
	constexpr uint32_t plaster[] = { 0xffedc1, 0xffb658, 0xff8c67, 0xfff9dd };
	list.push_transform(scale, 0, 0, x, roof);
	shape(list, plaster[style % 4], { 0,0, 26,-18, 53,0, 53,83, 0,83 });
	shape(list, 0xbd6362, { 53,0, 82,-7, 82,78, 53,83 });
	shape(list, 0xe74c36, { 26,-18, 58,-24, 87,-6, 53,2 });
	list.line(-3, 1, 26, -18, 5, Color::rgb(0xff773c));
	list.line(26, -18, 54, 1, 4, Color::rgb(0x9e3940));
	for (int i = 0; i < 6; i++) {
		const float u = 9 + 23 * (i % 3) + (i % 3 == 2 ? 8 : 0);
		const float v = 11 + 30 * (i / 3);
		list.rounded_rect({ u, v, 10, 18 }, 2, Color::rgb(0x174554));
		list.line(u - 2, v + 19, u + 12, v + 19, 2, Color::rgb(0xffd8ae));
	}
	list.pop_transform();
}

void village(DrawList &list)
{
	shape(list, 0x32615d, { 1280,419, 1400,349, 1496,311, 1550,256, 1689,240, 1850,148, 1920,122, 1920,440 });
	for (int i = 0; i < 18; i++) {
		cypress(list, 1450 + i * 28, 357 - i * 10, 47 + (i * 37) % 77);
	}
	for (int i = 0; i < 10; i++) {
		villa(list, 1394 + 54 * i, 350 - 16 * i + 9 * std::sin(i * 2.4f), 0.77f, i);
	}
	// A turquoise cupola breaks the sloping line of the tiled roofs.
	list.circle(1635, 192, 34, Color::rgb(0x006a79));
	list.arc(1635, 192, 34, 12, 4.76f, 1.6f, Color::rgb(0x29c6ae));
	list.line(1635, 145, 1635, 160, 4, Color::rgb(0x86384c));
	list.circle(1635, 145, 5, Color::rgb(0xffba40));
	list.rounded_rect({ 1601, 191, 68, 137 }, 0, Color::rgb(0xfff2ca));
	list.rounded_rect({ 1651, 191, 18, 137 }, 0, Color::rgb(0xf09869));
	for (int x : { 1607, 1630, 1654 }) {
		list.rounded_rect({ float(x), 202, 14, 33 }, 7, Color::rgb(0x134454));
	}
	for (int y : { 191, 237 }) {
		list.line(1597, y, 1671, y, 6, Color::rgb(0xffb865));
	}
	list.circle(1626, 262, 16, Color::rgb(0x1b5c62));
	list.line(1626, 250, 1626, 262, 2, Color::rgb(0xfff0c2));
	list.line(1626, 262, 1635, 267, 2, Color::rgb(0xfff0c2));
	for (int i = 0; i < 8; i++) {
		villa(list, 1370 + 74 * i, 378 - 16 * i + 14 * std::cos(i * 3.2f), 1.07f, i + 2);
	}
	cypress(list, 1549, 381, 112);
	cypress(list, 1581, 385, 92);
	cypress(list, 1809, 369, 149);
	for (int i = 0; i < 5; i++) {
		villa(list, 1496 + 92 * i, 406 - 19 * i + 10 * std::cos(i * 2.7f), 1.24f, i);
	}
	// The highest terraces descend into broken, sunlit rock at the quay.
	shape(list, 0x14475a, { 1296,474, 1340,445, 1343,415, 1452,416, 1512,448, 1616,427, 1748,401,
		1841,355, 1920,342, 1920,646, 1776,606, 1712,532, 1570,517, 1494,489, 1510,473 });
	shape(list, 0xfa9465, { 1296,474, 1340,445, 1343,415, 1421,416, 1387,430, 1379,454, 1340,455 });
	shape(list, 0xf69d68, { 1494,489, 1516,445, 1654,418, 1594,452, 1582,480, 1545,479, 1555,498 });
	shape(list, 0xd56855, { 1582,480, 1594,452, 1654,418, 1645,460, 1628,466, 1609,510 });
	shape(list, 0xffb56c, { 1665,519, 1725,468, 1732,409, 1841,355, 1791,436, 1808,461, 1752,458, 1725,519 });
	for (int i = 0; i < 42; i++) {
		const float x = 1514 + i * 10;
		const float y = 446 - i * 2.5f + 9 * std::sin(i * 0.6f);
		list.circle(x, y, 11 + i % 10, Color::rgb(i % 3 ? 0x086152 : 0x369467));
		list.circle(x - 5, y - 10, 4 + i % 4, Color::rgb(i % 4 ? 0xff5474 : 0xffab48));
	}
	cypress(list, 1896, 592, 310);
	cypress(list, 1848, 581, 235);
}

} // namespace

void coast(DrawList &list, float time, Color accent)
{
	const Color light = Color::rgb(0xfff6ca), teal = mix(Color::rgb(0x15bdbd), accent, 0.32f);
	const bool regatta = accent.r > 0.8f;
	const Color sky = Color::rgb(regatta ? 0x2b64ab : 0x119eba);
	list.gradient_rect({ 0, 0, 1920, 405 }, 0, sky, Color::rgb(regatta ? 0xffb98e : 0xffdfa7));
	list.glow({ 1011, 166, 176, 176 }, 88, 165, Color::rgb(0xffb554, 0.86f));
	list.circle(1099, 254, 88, light);
	for (int i = 0; i < 22; i++) {
		const float x = 500 + (i * 379) % 1200 + 24 * std::sin(time * 0.09f + i);
		const float y = 149 + (i * 51) % 204;
		list.line(x, y, x + 45 + (i * 47) % 185, y, 2 + i % 7, light.with_alpha(0.48f));
	}
	for (int i = 0; i < 7; i++) {
		const float x = 1197 + i * 41 + 23 * std::cos(time * 0.17f + i);
		const float y = 210 + (i * 53) % 85 + 9 * std::sin(time * 0.47f + i);
		const float w = 9 + i % 4 * 4, h = 6 + 4 * std::sin(time * 2 + i);
		shape(list, 0x14566a, { x-w,y-h, x-6,y-4, x,y, x+5,y-6, x+w,y-h-4, x+6,y-2, x,y+5, x-7,y-1 });
	}
	shape(list, 0x84aba9, { 0,403, 0,225, 643,237, 822,313, 870,307, 926,346, 983,357, 1087,403 });
	shape(list, 0x408899, { 0,405, 0,301, 716,288, 778,346, 816,338, 969,405 });
	shape(list, 0x69a3a1, { 1140,404, 1220,368, 1270,363, 1340,313, 1481,292, 1599,404 });
	list.gradient_rect({ 0, 402, 1920, 574 }, 0, teal, Color::rgb(0x004067));
	list.gradient_rect({ 0, 402, 1920, 68 }, 0, Color::rgb(0x087893), teal);
	for (int i = 0; i < 280; i++) {
		const float x = 380 + (i * 593) % 1520 + 15 * std::sin(i + time * 0.8f);
		const float y = 404 + (i * 157) % 326;
		const float width = (1 + (i % 14)) * (y - 350) * 0.036f;
		const Color paint = i % 3 ? Color::rgb(0x006584) : Color::rgb(0xbeffe3);
		list.line(x, y, x + width, y, 1 + i % 5, paint.with_alpha(0.29f));
	}
	for (int i = 0; i < 92; i++) {
		const float y = i * 2.5f;
		const float x = 1099 + (55 + y * 0.43f) * std::sin(i * 3.89f + time * 0.33f);
		const float flash = 0.55f + 0.44f * std::cos(i + time * 2.1f);
		list.line(x, 404 + y, x + 7 + 49 * flash, 404 + y, 1 + i % 4, light.with_alpha(flash));
	}
	if (regatta) {
		sailboat(list, 970, 445, 0.29f, time + 4);
		sailboat(list, 864, 465, 0.4f, time + 2);
		sailboat(list, 1050, 489, 0.62f, time + 1);
	} else {
		sailboat(list, 862, 459, 0.43f, time + 2);
	}
	village(list);
	for (int i = 0; i < 12; i++) {
		const float x = 1292 + i * 41 + 5 * std::sin(time + i);
		const float y = 476 + std::fmax(0.0f, i - 4.0f) * 8.7f;
		list.line(x, y, x + 25 + i % 4 * 8, y, 3, light.with_alpha(0.82f));
	}
	sailboat(list, 1217, 546, 1.12f, time);
}

} // namespace ps5ui::maria
