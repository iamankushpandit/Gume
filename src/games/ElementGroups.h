// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stdint.h>

#include "ui/Lang.h"

/*
 * The groups a young player can light up on the periodic table: the ten
 * families the chart is coloured by, and the three states at room
 * temperature -- "which ones are gases?" was the question that started it.
 * Pure C++ (it takes a family and a state, not an ElementFact), host-tested
 * by test/host/element_groups_test.cpp, which also holds every family's tint
 * to a readable ink.
 *
 * Group 0 is none: every square lit, as the chart always was. 1..10 are the
 * families, ELEM_* + 1 (ElementData.h). 11..13 are Gases, Liquids, Solids.
 *
 * The words are written for a seven-year-old who has never met chemistry,
 * and in plurals, because a group is a set of squares. A description is at
 * most DESC_MAX characters: two lines of the gap panel's font 1 in
 * landscape, three in portrait (the test holds it).
 */
namespace ElementGroups {

constexpr uint8_t NONE  = 0;
constexpr uint8_t GAS   = 11;
constexpr uint8_t LIQUID = 12;
constexpr uint8_t SOLID = 13;
constexpr uint8_t COUNT = 14;   // NONE included
constexpr uint8_t DESC_MAX = 52;

/* ELEM_* family index -> group, and back. */
constexpr uint8_t ofFamily(uint8_t family) { return static_cast<uint8_t>(family + 1); }
constexpr bool isFamily(uint8_t group) { return group >= 1 && group <= 10; }
constexpr bool isState(uint8_t group) { return group >= GAS && group <= SOLID; }
constexpr uint8_t familyOf(uint8_t group) { return static_cast<uint8_t>(group - 1); }

inline const char* label(uint8_t group) {
    static const char* const LABELS[COUNT] = {
        Lang::key("Every group"),
        Lang::key("Alkali metals"), Lang::key("Alkaline earths"), Lang::key("Transition metals"), Lang::key("Other metals"),
        Lang::key("Metalloids"), Lang::key("Nonmetals"), Lang::key("Halogens"), Lang::key("Noble gases"), Lang::key("Rare earths"),
        Lang::key("Radioactive metals"),
        Lang::key("Gases"), Lang::key("Liquids"), Lang::key("Solids"),
    };
    return group < COUNT ? LABELS[group] : "?";
}

inline const char* describe(uint8_t group) {
    static const char* const WORDS[COUNT] = {
        Lang::key("Each color is a family. Tap here to light one up."),
        Lang::key("Soft metals that fizz and pop in water."),
        Lang::key("Shiny metals in rocks, chalk and your bones."),
        Lang::key("Hard shiny metals, like iron, copper and gold."),
        Lang::key("Softer metals, like tin, lead and aluminum."),
        Lang::key("Half metal, half not. Computer chips use them."),
        Lang::key("Not metals. Air and every living thing."),
        Lang::key("Strong stuff that cleans water and kills germs."),
        Lang::key("Gases that hardly ever join with anything."),
        Lang::key("Metals in magnets, screens and lasers."),
        Lang::key("Heavy metals that give off invisible rays."),
        Lang::key("Like air: they float about and fill a room."),
        Lang::key("Runny at room temperature. There are only two!"),
        Lang::key("Hard to the touch, like a coin or a rock."),
    };
    return group < COUNT ? WORDS[group] : "";
}

/** Whether an element of `family` and `state` (ElementData.h's ELEM_*
 *  indices) belongs to `group`. Group NONE holds everything. */
constexpr bool holds(uint8_t group, uint8_t family, uint8_t state) {
    return group == NONE ? true
         : isFamily(group) ? familyOf(group) == family
         : isState(group) ? static_cast<uint8_t>(group - GAS) == (state == 2 ? 0 : state == 1 ? 1 : 2)
         : false;
}

/* Each family's tint, as RGB. Light, so one dark ink reads on all ten; the
 * test holds each at 7:1 or better against the ink Ui::onFill() picks. They
 * are fixed rather than themed because they ARE the chart -- a family is the
 * same colour on every console, as on a wall chart -- the way Cinnamon's pads
 * and Mosaic's tiles are. */
struct Rgb { uint8_t r, g, b; };
inline Rgb familyTint(uint8_t family) {
    static const Rgb TINTS[10] = {
        {255, 122,  92},   // alkali
        {255, 190,  84},   // alkaline earth
        {166, 182, 204},   // transition
        {126, 206, 194},   // other metal
        {192, 164, 244},   // metalloid
        {126, 220, 146},   // nonmetal
        {248, 226, 112},   // halogen
        {134, 184, 255},   // noble gas
        {242, 154, 202},   // rare earth
        {214, 136, 154},   // radioactive
    };
    return family < 10 ? TINTS[family] : Rgb{180, 180, 180};
}

/* The picker's order: states first -- the owner's own question -- then the
 * families from left to right across the chart, then "show them all". */
constexpr uint8_t PICK_ORDER[COUNT] = {GAS, LIQUID, SOLID, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, NONE};

}  // namespace ElementGroups
