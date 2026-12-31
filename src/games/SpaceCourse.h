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
#include <stdio.h>
#include <string.h>

#include "ui/Lang.h"

/* WHAT SPACE TEACHES, LEVEL BY LEVEL.
 *
 * Space had 41 questions in three levels, worked out from the right answers
 * of this visit -- so every visit began again with the same twelve. This
 * course has eight: the Sun, Earth and Moon; the eight planets, in order;
 * rocky worlds and giants; moons and small worlds; the air above us; days,
 * years and seasons; exploring space; stars and beyond. Four of them also
 * GENERATE questions from the planets and the layers of air in order
 * ("Which planet is fifth from the Sun?", "Which layer is just below the
 * mesosphere?", "Which of these is an ice giant?", "Which of these has the
 * longest year?"), so a player learns the order rather than a list.
 *
 * Every question is option 0 right, written that way so the table cannot
 * say a wrong thing by a transposed index; the game shuffles the buttons.
 * Every sentence has to fit the screen: a question within three lines of
 * about 36 characters, an option within 20, a fact within two lines of 48.
 * test/host/space_course_test.cpp checks all three, and that no question
 * offers the same answer twice.
 *
 * Pure C++, no Arduino. Randomness comes in as a number. */
namespace SpaceCourse {

constexpr uint8_t LEVEL_COUNT = 8;

struct Level {
    const char* name;
};

inline constexpr Level LEVELS[LEVEL_COUNT] = {
    {Lang::key("Sun, Earth and Moon")}, {Lang::key("The eight planets")}, {Lang::key("Rocky worlds, giants")},
    {Lang::key("Moons, small worlds")}, {Lang::key("The air above us")},  {Lang::key("Days, years, seasons")},
    {Lang::key("Exploring space")},     {Lang::key("Stars and beyond")},
};

inline uint8_t clampLevel(uint8_t level) {
    return level == 0 ? 1 : (level > LEVEL_COUNT ? LEVEL_COUNT : level);
}
inline const char* levelName(uint8_t level) { return LEVELS[clampLevel(level) - 1].name; }

/* The English line's budget, which the host test holds; a buffer for the
 * line as drawn takes LEVEL_LINE_ROOM, because a translation may take three
 * times the bytes. */
constexpr uint8_t LEVEL_LINE_MAX = 30;
constexpr size_t LEVEL_LINE_ROOM = 3 * LEVEL_LINE_MAX;
inline int levelLine(uint8_t level, char* out, size_t len, Lang::Words tr = Lang::asIs) {
    return snprintf(out, len, tr("Level %u: %s"), static_cast<unsigned>(clampLevel(level)),
                    tr(levelName(level)));
}

/* One written question. options[0] is the answer. */
struct Row {
    uint8_t level;
    const char* question;
    const char* options[4];
    const char* fact;
};

inline constexpr Row ROWS[] = {
    // ---- 1. Sun, Earth and Moon ----
    {1, Lang::key("Which planet do we live on?"), {Lang::key("Earth"), Lang::key("Mars"), Lang::key("Venus"), Lang::key("Jupiter")},
     Lang::key("Earth is the only world we know of with liquid water on its surface.")},
    {1, Lang::key("What is the Sun?"), {Lang::key("A star"), Lang::key("A planet"), Lang::key("A moon"), Lang::key("A comet")},
     Lang::key("The Sun is a star, like the ones you see at night, only very much nearer.")},
    {1, Lang::key("What goes round the Earth?"), {Lang::key("The Moon"), Lang::key("The Sun"), Lang::key("Mars"), Lang::key("Venus")},
     Lang::key("The Moon takes about 27 days to go all the way round us.")},
    {1, Lang::key("What makes day and night?"), {Lang::key("Earth spinning"), Lang::key("The Moon"), Lang::key("Clouds"), Lang::key("The Sun moving")},
     Lang::key("Earth turns once a day, so your side faces the Sun and then faces away.")},
    {1, Lang::key("How long does Earth take to circle the Sun?"), {Lang::key("One year"), Lang::key("One day"), Lang::key("One month"), Lang::key("One week")},
     Lang::key("That trip is what a year is: one lap of the Sun.")},
    {1, Lang::key("Where does the Moon's light come from?"), {Lang::key("The Sun"), Lang::key("Its own fire"), Lang::key("The Earth"), Lang::key("The stars")},
     Lang::key("The Moon makes no light at all. It is a mirror for sunlight.")},
    {1, Lang::key("What covers most of the Moon?"), {Lang::key("Craters and dust"), Lang::key("Water"), Lang::key("Forest"), Lang::key("Ice caps")},
     Lang::key("With no air to wear them away, the Moon's craters stay for billions of years.")},
    {1, Lang::key("Where does the Sun rise?"), {Lang::key("In the east"), Lang::key("In the west"), Lang::key("In the north"), Lang::key("In the south")},
     Lang::key("Earth spins towards the east, so the Sun comes up on that side.")},
    {1, Lang::key("Which star is nearest to us?"), {Lang::key("The Sun"), Lang::key("The North Star"), Lang::key("Sirius"), Lang::key("Vega")},
     Lang::key("The Sun is a star, and no other star comes anywhere near as close.")},
    {1, Lang::key("How many moons does Earth have?"), {Lang::key("One"), Lang::key("Two"), Lang::key("None"), Lang::key("Four")},
     Lang::key("Earth has just one moon, which is why we simply call it the Moon.")},
    {1, Lang::key("Why do we always see the same side of the Moon?"),
     {Lang::key("It turns once a lap"), Lang::key("It never turns"), Lang::key("Clouds hide it"), Lang::key("Earth turns it")},
     Lang::key("The Moon spins once for every trip round us, so one face always looks our way.")},
    {1, Lang::key("What are the Moon's changing shapes called?"), {Lang::key("Phases"), Lang::key("Seasons"), Lang::key("Tides"), Lang::key("Eclipses")},
     Lang::key("From new moon to full moon and back, the phases repeat about once a month.")},
    {1, Lang::key("About how far away is the Moon?"), {Lang::key("384,000 km"), Lang::key("3,840 km"), Lang::key("38 km"), Lang::key("38 million km")},
     Lang::key("A car driving day and night would take about five months to get there.")},
    {1, Lang::key("When did people first walk on the Moon?"), {Lang::key("1969"), Lang::key("1909"), Lang::key("1999"), Lang::key("2019")},
     Lang::key("Neil Armstrong and Buzz Aldrin stepped onto the Moon in July 1969.")},
    {1, Lang::key("On the Moon, how heavy would you feel?"),
     {Lang::key("About a sixth"), Lang::key("Twice as heavy"), Lang::key("Just the same"), Lang::key("Ten times as heavy")},
     Lang::key("The Moon's pull is about a sixth of Earth's, so you could jump much higher.")},
    {1, Lang::key("About how many Earths would fit across the Sun?"),
     {Lang::key("About 109"), Lang::key("About 10"), Lang::key("About 2"), Lang::key("About 1,000")},
     Lang::key("The Sun is about 109 times as wide as the Earth.")},

    // ---- 2. The eight planets ----
    {2, Lang::key("Which planet is closest to the Sun?"), {Lang::key("Mercury"), Lang::key("Venus"), Lang::key("Earth"), Lang::key("Mars")},
     Lang::key("Mercury is so close that it races all the way round the Sun in 88 days.")},
    {2, Lang::key("Which planet is called the Red Planet?"), {Lang::key("Mars"), Lang::key("Saturn"), Lang::key("Neptune"), Lang::key("Mercury")},
     Lang::key("Mars looks red because its dust is full of rust, the same as an old nail.")},
    {2, Lang::key("How many planets go round our Sun?"), {Lang::key("Eight"), Lang::key("Nine"), Lang::key("Seven"), Lang::key("Ten")},
     Lang::key("Eight since 2006, when Pluto was moved to a new group: the dwarf planets.")},
    {2, Lang::key("Which planet has bright rings round it?"), {Lang::key("Saturn"), Lang::key("Earth"), Lang::key("Mars"), Lang::key("Mercury")},
     Lang::key("Saturn's rings are countless pieces of ice and rock, most smaller than a car.")},
    {2, Lang::key("Which planet is the largest?"), {Lang::key("Jupiter"), Lang::key("Saturn"), Lang::key("Earth"), Lang::key("Neptune")},
     Lang::key("Jupiter is so big that every other planet would fit inside it together.")},
    {2, Lang::key("Which planet has a Great Red Spot?"), {Lang::key("Jupiter"), Lang::key("Mars"), Lang::key("Venus"), Lang::key("Uranus")},
     Lang::key("The Great Red Spot is a storm on Jupiter, wider than the whole Earth.")},
    {2, Lang::key("Which planet is furthest from the Sun?"), {Lang::key("Neptune"), Lang::key("Uranus"), Lang::key("Saturn"), Lang::key("Jupiter")},
     Lang::key("Neptune takes 165 Earth years to go round once.")},
    {2, Lang::key("Which planet is the hottest?"), {Lang::key("Venus"), Lang::key("Mercury"), Lang::key("Mars"), Lang::key("Jupiter")},
     Lang::key("Venus beats Mercury: its thick clouds hold the heat in like a blanket.")},
    {2, Lang::key("Which planet is the smallest?"), {Lang::key("Mercury"), Lang::key("Mars"), Lang::key("Venus"), Lang::key("Earth")},
     Lang::key("Mercury is only a little bigger than our Moon.")},
    {2, Lang::key("Which planet shines brightest in our sky?"), {Lang::key("Venus"), Lang::key("Mars"), Lang::key("Jupiter"), Lang::key("Saturn")},
     Lang::key("Venus is called the morning or evening star, though it is a planet.")},

    // ---- 3. Rocky worlds and giants ----
    {3, Lang::key("Which planet spins on its side?"), {Lang::key("Uranus"), Lang::key("Neptune"), Lang::key("Saturn"), Lang::key("Mars")},
     Lang::key("Uranus is tipped right over, so it rolls round the Sun rather than spins.")},
    {3, Lang::key("Which planet has the biggest volcano?"), {Lang::key("Mars"), Lang::key("Earth"), Lang::key("Venus"), Lang::key("Jupiter")},
     Lang::key("Olympus Mons on Mars stands about three times as tall as Everest.")},
    {3, Lang::key("Which planet is nearly Earth's size?"), {Lang::key("Venus"), Lang::key("Mars"), Lang::key("Mercury"), Lang::key("Jupiter")},
     Lang::key("Venus is almost our twin in size, and nothing like us in any other way.")},
    {3, Lang::key("On which planet is a day longer than its year?"), {Lang::key("Venus"), Lang::key("Mercury"), Lang::key("Mars"), Lang::key("Jupiter")},
     Lang::key("Venus turns so slowly that it goes round the Sun before it spins once.")},
    {3, Lang::key("Which planet spins backwards?"), {Lang::key("Venus"), Lang::key("Earth"), Lang::key("Mars"), Lang::key("Saturn")},
     Lang::key("On Venus the Sun rises in the west, because it spins the other way.")},
    {3, Lang::key("Which planet has the shortest day?"), {Lang::key("Jupiter"), Lang::key("Earth"), Lang::key("Mercury"), Lang::key("Venus")},
     Lang::key("Jupiter spins round in about 10 hours, though it is the biggest planet.")},
    {3, Lang::key("Which planet is less dense than water?"), {Lang::key("Saturn"), Lang::key("Jupiter"), Lang::key("Earth"), Lang::key("Mars")},
     Lang::key("Saturn is so light for its size it would float, if a bath were big enough.")},
    {3, Lang::key("Which planet has the fastest winds?"), {Lang::key("Neptune"), Lang::key("Earth"), Lang::key("Mars"), Lang::key("Venus")},
     Lang::key("Winds on Neptune blow faster than 2,000 km an hour.")},
    {3, Lang::key("Why are Uranus and Neptune blue?"), {Lang::key("Methane gas"), Lang::key("Water"), Lang::key("Ice caps"), Lang::key("Blue rock")},
     Lang::key("Methane in their air soaks up red light, so blue light bounces back.")},
    {3, Lang::key("Which giant planets have rings?"),
     {Lang::key("All four"), Lang::key("Only Saturn"), Lang::key("Saturn and Jupiter"), Lang::key("None of them")},
     Lang::key("Saturn's are brightest, but Jupiter, Uranus and Neptune have faint rings.")},
    {3, Lang::key("What are Jupiter and Saturn mostly made of?"),
     {Lang::key("Hydrogen and helium"), Lang::key("Rock"), Lang::key("Iron"), Lang::key("Water")},
     Lang::key("They are giant balls of gas with no solid ground to stand on.")},
    {3, Lang::key("What is the air on Venus mostly?"), {Lang::key("Carbon dioxide"), Lang::key("Oxygen"), Lang::key("Nitrogen"), Lang::key("Water vapour")},
     Lang::key("Its thick carbon dioxide air traps heat, so Venus is hotter than Mercury.")},
    {3, Lang::key("Which planet has white ice caps at its poles?"), {Lang::key("Mars"), Lang::key("Venus"), Lang::key("Mercury"), Lang::key("Jupiter")},
     Lang::key("Mars has caps of frozen water and frozen carbon dioxide.")},
    {3, Lang::key("Which planet has the longest canyon?"), {Lang::key("Mars"), Lang::key("Earth"), Lang::key("Venus"), Lang::key("Mercury")},
     Lang::key("Valles Marineris on Mars would stretch nearly across the United States.")},
    {3, Lang::key("Which planet has almost no air?"), {Lang::key("Mercury"), Lang::key("Venus"), Lang::key("Earth"), Lang::key("Mars")},
     Lang::key("Mercury is too small and too hot to hold on to air.")},

    // ---- 4. Moons and small worlds ----
    {4, Lang::key("What lies between Mars and Jupiter?"), {Lang::key("Asteroid belt"), Lang::key("A ring"), Lang::key("A comet"), Lang::key("A moon")},
     Lang::key("Millions of rocks circle there, left over from when the planets formed.")},
    {4, Lang::key("What is Pluto called now?"), {Lang::key("A dwarf planet"), Lang::key("A planet"), Lang::key("A moon"), Lang::key("A star")},
     Lang::key("Pluto is too small to have swept its orbit clear, so it got its own group.")},
    {4, Lang::key("What is a comet mostly made of?"), {Lang::key("Ice and dust"), Lang::key("Iron"), Lang::key("Gas only"), Lang::key("Rock only")},
     Lang::key("A comet grows its tail when the Sun warms it and the ice turns to gas.")},
    {4, Lang::key("Which planet has no moon at all?"), {Lang::key("Venus"), Lang::key("Earth"), Lang::key("Mars"), Lang::key("Jupiter")},
     Lang::key("Venus and Mercury are the only planets with no moon of their own.")},
    {4, Lang::key("What is Saturn's largest moon?"), {Lang::key("Titan"), Lang::key("Europa"), Lang::key("Io"), Lang::key("Callisto")},
     Lang::key("Titan has a thick orange atmosphere and lakes, though of methane not water.")},
    {4, Lang::key("How many moons does Mars have?"), {Lang::key("Two"), Lang::key("One"), Lang::key("None"), Lang::key("Four")},
     Lang::key("Mars has two small moons, shaped more like potatoes than balls.")},
    {4, Lang::key("What are Mars's two moons called?"),
     {Lang::key("Phobos and Deimos"), Lang::key("Io and Europa"), Lang::key("Titan and Rhea"), Lang::key("Luna and Sol")},
     Lang::key("Phobos and Deimos may be asteroids that Mars caught long ago.")},
    {4, Lang::key("What is the largest moon in the solar system?"), {Lang::key("Ganymede"), Lang::key("Titan"), Lang::key("Our Moon"), Lang::key("Io")},
     Lang::key("Jupiter's moon Ganymede is bigger than the planet Mercury.")},
    {4, Lang::key("Which moon has the most volcanoes?"), {Lang::key("Io"), Lang::key("Europa"), Lang::key("Titan"), Lang::key("Our Moon")},
     Lang::key("Jupiter's moon Io is the most volcanic world we know of.")},
    {4, Lang::key("Which moon may hide an ocean under its ice?"), {Lang::key("Europa"), Lang::key("Io"), Lang::key("Phobos"), Lang::key("Our Moon")},
     Lang::key("Europa is thought to have a salty ocean beneath its icy crust.")},
    {4, Lang::key("Who found Jupiter's four big moons?"), {Lang::key("Galileo"), Lang::key("Newton"), Lang::key("Copernicus"), Lang::key("Einstein")},
     Lang::key("Galileo saw them through his telescope in 1610.")},
    {4, Lang::key("Which planet has the most known moons?"), {Lang::key("Saturn"), Lang::key("Earth"), Lang::key("Mars"), Lang::key("Neptune")},
     Lang::key("Saturn has the most known moons, and new ones are still being found.")},
    {4, Lang::key("What is the largest thing in the asteroid belt?"), {Lang::key("Ceres"), Lang::key("Pluto"), Lang::key("Phobos"), Lang::key("Halley")},
     Lang::key("Ceres is so big that it counts as a dwarf planet, like Pluto.")},
    {4, Lang::key("What is Pluto's largest moon?"), {Lang::key("Charon"), Lang::key("Titan"), Lang::key("Triton"), Lang::key("Io")},
     Lang::key("Charon is half as wide as Pluto, so the two circle each other.")},
    {4, Lang::key("What lies beyond Neptune?"), {Lang::key("The Kuiper belt"), Lang::key("The asteroid belt"), Lang::key("The Sun"), Lang::key("Mars")},
     Lang::key("The Kuiper belt is a ring of icy worlds, and Pluto is one of them.")},
    {4, Lang::key("Which way does a comet's tail point?"),
     {Lang::key("Away from the Sun"), Lang::key("Towards the Sun"), Lang::key("Towards Earth"), Lang::key("Straight down")},
     Lang::key("Sunlight and the solar wind push the tail away from the Sun.")},
    {4, Lang::key("How often does Halley's Comet come back?"),
     {Lang::key("About every 76 years"), Lang::key("Every year"), Lang::key("Every 10 years"), Lang::key("Every 1,000 years")},
     Lang::key("Halley's Comet was last seen in 1986, and returns in 2061.")},
    {4, Lang::key("What is a meteor?"), {Lang::key("A streak of light"), Lang::key("A planet"), Lang::key("A moon"), Lang::key("A star")},
     Lang::key("A meteor is the glow of a grain of space dust burning up in our air.")},
    {4, Lang::key("What is a meteorite?"), {Lang::key("A rock that landed"), Lang::key("A shooting star"), Lang::key("A comet's tail"), Lang::key("A small moon")},
     Lang::key("A meteorite is a piece of space rock that reaches the ground.")},
    {4, Lang::key("Which moon circles its planet backwards?"), {Lang::key("Triton"), Lang::key("Titan"), Lang::key("Our Moon"), Lang::key("Io")},
     Lang::key("Neptune's moon Triton goes round the opposite way to Neptune's spin.")},
    {4, Lang::key("Which moon shoots jets of water into space?"), {Lang::key("Enceladus"), Lang::key("Our Moon"), Lang::key("Phobos"), Lang::key("Ganymede")},
     Lang::key("Enceladus, a moon of Saturn, sprays water from cracks near its south pole.")},

    // ---- 5. The air above us ----
    {5, Lang::key("Which layer of air do we breathe in?"),
     {Lang::key("Troposphere"), Lang::key("Stratosphere"), Lang::key("Mesosphere"), Lang::key("Thermosphere")},
     Lang::key("The troposphere is the bottom layer, and all our weather happens in it.")},
    {5, Lang::key("Which layer sits just above the troposphere?"),
     {Lang::key("Stratosphere"), Lang::key("Mesosphere"), Lang::key("Exosphere"), Lang::key("Thermosphere")},
     Lang::key("The stratosphere is calm and dry, and it gets warmer as you go up.")},
    {5, Lang::key("Where is the ozone layer?"), {Lang::key("Stratosphere"), Lang::key("Troposphere"), Lang::key("Mesosphere"), Lang::key("Exosphere")},
     Lang::key("Ozone up there soaks up the Sun's ultraviolet light before it reaches us.")},
    {5, Lang::key("Where do airliners fly?"), {Lang::key("Stratosphere"), Lang::key("Mesosphere"), Lang::key("Thermosphere"), Lang::key("Exosphere")},
     Lang::key("Jets cruise at the very bottom of the stratosphere, or just below it.")},
    {5, Lang::key("Where do most meteors burn up?"), {Lang::key("Mesosphere"), Lang::key("Troposphere"), Lang::key("Stratosphere"), Lang::key("Exosphere")},
     Lang::key("Shooting stars are grains of dust burning up about 80 km above you.")},
    {5, Lang::key("Which layer of air is the outermost?"),
     {Lang::key("Exosphere"), Lang::key("Thermosphere"), Lang::key("Mesosphere"), Lang::key("Stratosphere")},
     Lang::key("The exosphere is so thin that its air slowly leaks away into space.")},
    {5, Lang::key("Which layer does the Space Station orbit in?"),
     {Lang::key("Thermosphere"), Lang::key("Stratosphere"), Lang::key("Mesosphere"), Lang::key("Troposphere")},
     Lang::key("The station circles about 400 km up, inside the very thin thermosphere.")},
    {5, Lang::key("Which layer are the auroras seen in?"),
     {Lang::key("Thermosphere"), Lang::key("Troposphere"), Lang::key("Stratosphere"), Lang::key("Exosphere")},
     Lang::key("The northern lights glow where the Sun's particles hit that thin air.")},
    {5, Lang::key("What is the line where space begins called?"),
     {Lang::key("The Karman line"), Lang::key("The equator"), Lang::key("The horizon"), Lang::key("The tropic")},
     Lang::key("By agreement space starts 100 km up, at the Karman line.")},
    {5, Lang::key("Which gas is most of the air?"), {Lang::key("Nitrogen"), Lang::key("Oxygen"), Lang::key("Carbon dioxide"), Lang::key("Hydrogen")},
     Lang::key("Air is about 78% nitrogen. Only a fifth of it is the oxygen you use.")},
    {5, Lang::key("Which layer of air is the coldest?"),
     {Lang::key("Mesosphere"), Lang::key("Troposphere"), Lang::key("Thermosphere"), Lang::key("Stratosphere")},
     Lang::key("The top of the mesosphere reaches about -90C, the coldest air there is.")},
    {5, Lang::key("Why is the sky blue?"), {Lang::key("Air scatters it"), Lang::key("The sea"), Lang::key("Oxygen is blue"), Lang::key("Ice crystals")},
     Lang::key("Air scatters blue light in every direction, so it reaches you from all over.")},
    {5, Lang::key("How much of the air is oxygen?"), {Lang::key("About a fifth"), Lang::key("About half"), Lang::key("Nearly all"), Lang::key("None of it")},
     Lang::key("Most air is nitrogen; about one part in five is the oxygen we breathe.")},
    {5, Lang::key("Which layer of air is the hottest?"),
     {Lang::key("Thermosphere"), Lang::key("Troposphere"), Lang::key("Mesosphere"), Lang::key("Stratosphere")},
     Lang::key("The thin thermosphere soaks up the Sun's strongest rays and gets very hot.")},
    {5, Lang::key("What happens to air as you go higher?"),
     {Lang::key("It gets thinner"), Lang::key("It gets thicker"), Lang::key("It stays the same"), Lang::key("It turns blue")},
     Lang::key("High on a mountain each breath holds less air, so climbers carry oxygen.")},
    {5, Lang::key("What turns the solar wind aside from Earth?"),
     {Lang::key("Its magnetic field"), Lang::key("The Moon"), Lang::key("Clouds"), Lang::key("The ozone layer")},
     Lang::key("Earth's magnetic field steers most of the Sun's particles around us.")},

    // ---- 6. Days, years and seasons ----
    {6, Lang::key("What holds the planets round the Sun?"), {Lang::key("Gravity"), Lang::key("Magnets"), Lang::key("Wind"), Lang::key("Air")},
     Lang::key("The same pull that brings a dropped ball down holds Earth on its path.")},
    {6, Lang::key("How long does sunlight take to reach us?"),
     {Lang::key("About 8 minutes"), Lang::key("One second"), Lang::key("One hour"), Lang::key("One day")},
     Lang::key("Sunlight you feel now left the Sun about eight minutes ago.")},
    {6, Lang::key("What gives us the seasons?"), {Lang::key("Earth's tilt"), Lang::key("Being nearer"), Lang::key("The Moon"), Lang::key("Clouds")},
     Lang::key("Earth leans over, so each half gets more sunlight for part of the year.")},
    {6, Lang::key("Which planet has the shortest year?"), {Lang::key("Mercury"), Lang::key("Venus"), Lang::key("Earth"), Lang::key("Mars")},
     Lang::key("Mercury goes round the Sun in just 88 days.")},
    {6, Lang::key("How long is a year on Mars?"), {Lang::key("687 Earth days"), Lang::key("365 days"), Lang::key("88 days"), Lang::key("12 years")},
     Lang::key("Mars is further out, so its trip round the Sun takes almost two of ours.")},
    {6, Lang::key("About how long is a year on Jupiter?"),
     {Lang::key("About 12 years"), Lang::key("One year"), Lang::key("About 2 years"), Lang::key("About 100 years")},
     Lang::key("Jupiter takes about 12 Earth years to go round the Sun once.")},
    {6, Lang::key("How far is Earth tilted?"),
     {Lang::key("About 23.5 degrees"), Lang::key("Not at all"), Lang::key("About 90 degrees"), Lang::key("About 45 degrees")},
     Lang::key("That tilt is why summer and winter take turns in the two halves of Earth.")},
    {6, Lang::key("Why do we have leap years?"),
     {Lang::key("An extra 1/4 day"), Lang::key("The Moon is late"), Lang::key("Earth slows down"), Lang::key("To fit a holiday")},
     Lang::key("A year is about 365 and a quarter days, so every fourth year gets a day more.")},
    {6, Lang::key("What causes most of the tides?"), {Lang::key("The Moon"), Lang::key("The wind"), Lang::key("Earthquakes"), Lang::key("Rivers")},
     Lang::key("The Moon's pull lifts the oceans a little as Earth turns underneath it.")},
    {6, Lang::key("What is a solar eclipse?"),
     {Lang::key("Moon hides the Sun"), Lang::key("Earth hides the Moon"), Lang::key("The Sun goes out"), Lang::key("A cloudy day")},
     Lang::key("The Moon passes between us and the Sun. Never look straight at it.")},
    {6, Lang::key("What darkens the Moon in a lunar eclipse?"),
     {Lang::key("Earth's shadow"), Lang::key("The Sun's shadow"), Lang::key("Clouds"), Lang::key("Night")},
     Lang::key("Earth passes between the Sun and the Moon, and its shadow falls on the Moon.")},
    {6, Lang::key("How often do the Moon's phases repeat?"),
     {Lang::key("About 29.5 days"), Lang::key("Every day"), Lang::key("Every year"), Lang::key("Every week")},
     Lang::key("From one full moon to the next is about 29 and a half days.")},
    {6, Lang::key("Which planets take longest to go round?"),
     {Lang::key("The furthest ones"), Lang::key("The biggest ones"), Lang::key("The nearest ones"), Lang::key("The smallest ones")},
     Lang::key("The further a planet is from the Sun, the longer its path and its year.")},
    {6, Lang::key("What shape are the planets' orbits?"),
     {Lang::key("Stretched circles"), Lang::key("Squares"), Lang::key("Straight lines"), Lang::key("Zigzags")},
     Lang::key("Orbits are ellipses: circles stretched a little out of shape.")},
    {6, Lang::key("Why do astronauts float in the Space Station?"),
     {Lang::key("They are falling"), Lang::key("There is no gravity"), Lang::key("They are light"), Lang::key("Magnets")},
     Lang::key("They are falling round the Earth all the time, so they never hit it.")},

    // ---- 7. Exploring space ----
    {7, Lang::key("What was the first satellite in space?"), {Lang::key("Sputnik 1"), Lang::key("Hubble"), Lang::key("Apollo 11"), Lang::key("Voyager 1")},
     Lang::key("Sputnik 1 went into orbit in 1957 and beeped as it circled Earth.")},
    {7, Lang::key("Who was the first person in space?"),
     {Lang::key("Yuri Gagarin"), Lang::key("Neil Armstrong"), Lang::key("Buzz Aldrin"), Lang::key("Sally Ride")},
     Lang::key("Yuri Gagarin circled the Earth once in 1961.")},
    {7, Lang::key("Which mission first landed people on the Moon?"),
     {Lang::key("Apollo 11"), Lang::key("Apollo 1"), Lang::key("Sputnik 1"), Lang::key("Gemini 4")},
     Lang::key("Apollo 11 landed on the Moon in July 1969.")},
    {7, Lang::key("Who first stepped onto the Moon?"),
     {Lang::key("Neil Armstrong"), Lang::key("Yuri Gagarin"), Lang::key("Buzz Aldrin"), Lang::key("John Glenn")},
     Lang::key("Neil Armstrong stepped out first, and Buzz Aldrin followed him.")},
    {7, Lang::key("How many people have walked on the Moon?"), {Lang::key("Twelve"), Lang::key("Two"), Lang::key("Fifty"), Lang::key("None")},
     Lang::key("Twelve astronauts walked on the Moon, all between 1969 and 1972.")},
    {7, Lang::key("How long does the Space Station take to circle Earth?"),
     {Lang::key("About 90 minutes"), Lang::key("About a day"), Lang::key("About a week"), Lang::key("About a year")},
     Lang::key("The crew sees about sixteen sunrises every day.")},
    {7, Lang::key("What is Hubble?"), {Lang::key("A space telescope"), Lang::key("A planet"), Lang::key("A rocket"), Lang::key("A moon")},
     Lang::key("Hubble has circled Earth since 1990, taking pictures above the blurring air.")},
    {7, Lang::key("What light does the James Webb telescope see?"),
     {Lang::key("Infrared"), Lang::key("X-rays"), Lang::key("Only red light"), Lang::key("Ultraviolet")},
     Lang::key("Infrared light shines through dust that hides stars from other cameras.")},
    {7, Lang::key("What is the most distant thing people have made?"),
     {Lang::key("Voyager 1"), Lang::key("Hubble"), Lang::key("The Space Station"), Lang::key("Apollo 11")},
     Lang::key("Voyager 1, launched in 1977, is now beyond the planets, between the stars.")},
    {7, Lang::key("Which spacecraft flew past Pluto in 2015?"),
     {Lang::key("New Horizons"), Lang::key("Voyager 1"), Lang::key("Apollo 11"), Lang::key("Hubble")},
     Lang::key("New Horizons sent back the first close pictures of Pluto, heart and all.")},
    {7, Lang::key("What made the first flight on another planet?"),
     {Lang::key("Ingenuity"), Lang::key("Sputnik 1"), Lang::key("Voyager 1"), Lang::key("Apollo 11")},
     Lang::key("The little helicopter Ingenuity first flew on Mars in 2021.")},
    {7, Lang::key("Which planet was first found with a telescope?"), {Lang::key("Uranus"), Lang::key("Mars"), Lang::key("Venus"), Lang::key("Saturn")},
     Lang::key("William Herschel found Uranus in 1781.")},
    {7, Lang::key("Which planet was predicted before it was seen?"), {Lang::key("Neptune"), Lang::key("Uranus"), Lang::key("Jupiter"), Lang::key("Mercury")},
     Lang::key("Astronomers worked out where Neptune must be, and found it there in 1846.")},
    {7, Lang::key("When was Pluto discovered?"), {Lang::key("1930"), Lang::key("1830"), Lang::key("1730"), Lang::key("1990")},
     Lang::key("Clyde Tombaugh spotted Pluto in 1930 by comparing photos of the sky.")},

    // ---- 8. Stars and beyond ----
    {8, Lang::key("What is the Sun mostly made of?"), {Lang::key("Hydrogen"), Lang::key("Oxygen"), Lang::key("Iron"), Lang::key("Carbon")},
     Lang::key("The Sun squeezes hydrogen into helium, and that is where its light comes from.")},
    {8, Lang::key("What does a light year measure?"), {Lang::key("Distance"), Lang::key("A length of time"), Lang::key("Weight"), Lang::key("Heat")},
     Lang::key("It is how far light travels in a year: about 9.5 trillion kilometres.")},
    {8, Lang::key("What is our galaxy called?"), {Lang::key("The Milky Way"), Lang::key("Andromeda"), Lang::key("Orion"), Lang::key("Cassiopeia")},
     Lang::key("Our galaxy holds a few hundred billion stars, and the Sun is one of them.")},
    {8, Lang::key("Which star is nearest beyond the Sun?"),
     {Lang::key("Proxima Centauri"), Lang::key("Sirius"), Lang::key("Polaris"), Lang::key("Betelgeuse")},
     Lang::key("Proxima Centauri is about 4.2 light years away.")},
    {8, Lang::key("Which is the brightest star in the night sky?"), {Lang::key("Sirius"), Lang::key("Polaris"), Lang::key("Vega"), Lang::key("Rigel")},
     Lang::key("Sirius, the Dog Star, outshines every other star at night.")},
    {8, Lang::key("Which star is the North Star?"), {Lang::key("Polaris"), Lang::key("Sirius"), Lang::key("The Sun"), Lang::key("Vega")},
     Lang::key("Polaris sits almost straight above Earth's North Pole, so it barely moves.")},
    {8, Lang::key("What is the nearest large galaxy?"),
     {Lang::key("Andromeda"), Lang::key("The Milky Way"), Lang::key("Orion"), Lang::key("The Big Dipper")},
     Lang::key("The Andromeda galaxy is about 2.5 million light years away.")},
    {8, Lang::key("Which stars are hottest?"), {Lang::key("Blue stars"), Lang::key("Red stars"), Lang::key("Yellow stars"), Lang::key("Orange stars")},
     Lang::key("A star's colour tells its heat: blue is hottest, red is coolest.")},
    {8, Lang::key("About how old is the Sun?"),
     {Lang::key("4.6 billion years"), Lang::key("4,600 years"), Lang::key("46 years"), Lang::key("460 years")},
     Lang::key("The Sun formed about 4.6 billion years ago, with the planets.")},
    {8, Lang::key("What will the Sun become in the far future?"),
     {Lang::key("A red giant"), Lang::key("A planet"), Lang::key("A comet"), Lang::key("A black hole")},
     Lang::key("In about five billion years the Sun will swell up into a red giant.")},
    {8, Lang::key("Can light escape a black hole?"), {Lang::key("No"), Lang::key("Yes"), Lang::key("Only red light"), Lang::key("Only by day")},
     Lang::key("A black hole pulls so hard that not even light gets out.")},
    {8, Lang::key("How many official constellations are there?"), {Lang::key("88"), Lang::key("12"), Lang::key("50"), Lang::key("200")},
     Lang::key("Astronomers split the whole sky into 88 official constellations.")},
    {8, Lang::key("How far does light travel in a second?"),
     {Lang::key("About 300,000 km"), Lang::key("About 300 km"), Lang::key("About 3 km"), Lang::key("About 30 km")},
     Lang::key("Light could go round the Earth more than seven times in one second.")},
    {8, Lang::key("How much of the solar system's mass is the Sun?"),
     {Lang::key("Over 99%"), Lang::key("About half"), Lang::key("About 10%"), Lang::key("About 1%")},
     Lang::key("Everything else, planets included, is less than one part in a hundred.")},
    {8, Lang::key("About how many Earths would fit inside the Sun?"),
     {Lang::key("About 1.3 million"), Lang::key("About 100"), Lang::key("About 1,000"), Lang::key("About 10")},
     Lang::key("The Sun is so big that over a million Earths would fit inside it.")},
    {8, Lang::key("How far away is the Sun?"),
     {Lang::key("150 million km"), Lang::key("150 km"), Lang::key("15,000 km"), Lang::key("1.5 billion km")},
     Lang::key("About 150 million km: sunlight takes about eight minutes to cross it.")},
};

constexpr uint16_t ROW_COUNT = sizeof(ROWS) / sizeof(ROWS[0]);

constexpr const char* PLANETS[8] = {Lang::key("Mercury"), Lang::key("Venus"), Lang::key("Earth"), Lang::key("Mars"),
                                    Lang::key("Jupiter"), Lang::key("Saturn"), Lang::key("Uranus"), Lang::key("Neptune")};
constexpr const char* ORDINALS[8] = {Lang::key("first"), Lang::key("second"), Lang::key("third"), Lang::key("fourth"),
                                     Lang::key("fifth"), Lang::key("sixth"), Lang::key("seventh"), Lang::key("eighth")};
constexpr const char* LAYERS[5] = {Lang::key("Troposphere"), Lang::key("Stratosphere"), Lang::key("Mesosphere"),
                                   Lang::key("Thermosphere"), Lang::key("Exosphere")};
constexpr const char* LAYERS_LOWER[5] = {Lang::key("troposphere"), Lang::key("stratosphere"), Lang::key("mesosphere"),
                                         Lang::key("thermosphere"), Lang::key("exosphere")};
/* 0 rocky, 1 gas giant, 2 ice giant. */
constexpr uint8_t PLANET_GROUP[8] = {0, 0, 0, 0, 1, 1, 2, 2};

/* Generated questions of a level, after its written rows:
 *  2: Nth from the Sun (8), next after X (7), just nearer the Sun than X
 *     (7), between X and Z (6) = 28
 *  3: which of these is rocky / a gas giant / an ice giant, one per planet = 8
 *  5: just above X (3: the troposphere's is written), just below X (4) = 7
 *  6: which of these four has the longest year (5) or the shortest (5) = 10 */
inline uint8_t generatedCount(uint8_t level) {
    switch (clampLevel(level)) {
        case 2: return 28;
        case 3: return 8;
        case 5: return 7;
        case 6: return 10;
        default: return 0;
    }
}

inline uint8_t rowCount(uint8_t level) {
    uint8_t n = 0;
    for (uint16_t i = 0; i < ROW_COUNT; ++i) n = static_cast<uint8_t>(n + (ROWS[i].level == level));
    return n;
}

inline uint16_t poolSize(uint8_t level) {
    level = clampLevel(level);
    return static_cast<uint16_t>(rowCount(level) + generatedCount(level));
}

constexpr uint8_t TEXT_MAX = 112;
constexpr uint8_t OPTION_MAX = 24;
constexpr uint8_t FACT_MAX = 104;
/* The question is composed in the language that is current when it is made
 * (a template and a name, each translated), so its buffer has room for a
 * translation: three times the English budget. The options and the fact are
 * kept in English and translated as they are drawn. */
constexpr size_t TEXT_ROOM = 3 * TEXT_MAX;

/* A question as the screen shows it. options[0] is the answer. `text` is in
 * the language make() was given; `options` and `fact` are English. */
struct Question {
    char text[TEXT_ROOM];
    char options[4][OPTION_MAX];
    char fact[FACT_MAX];
};

namespace detail {
inline uint32_t stir(uint32_t& s) {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}

/* Three wrong options from `names` (count of them), none equal to `answer`
 * and allowed by `ok`. */
template <typename Ok>
inline void fillWrong(Question& q, const char* const* names, uint8_t count, uint8_t answer,
                      uint32_t& s, Ok ok) {
    uint8_t used[8] = {answer};
    uint8_t n = 1;
    for (uint8_t slot = 1; slot < 4; ++slot) {
        uint8_t pick = answer;
        for (uint8_t tries = 0; tries < 64; ++tries) {
            const uint8_t c = static_cast<uint8_t>(stir(s) % count);
            bool taken = false;
            for (uint8_t k = 0; k < n; ++k) taken = taken || used[k] == c;
            if (taken || !ok(c)) continue;
            pick = c;
            break;
        }
        if (pick == answer) {   // never in practice; scan in order
            for (uint8_t c = 0; c < count && pick == answer; ++c) {
                bool taken = false;
                for (uint8_t k = 0; k < n; ++k) taken = taken || used[k] == c;
                if (!taken && ok(c)) pick = c;
            }
        }
        used[n++] = pick;
        snprintf(q.options[slot], OPTION_MAX, "%s", names[pick]);
    }
}

inline int dist(uint8_t a, uint8_t b) { return a > b ? a - b : b - a; }
}  // namespace detail

/* Question `item` of `level` (item < poolSize(level)). The question is
 * written through `tr`: the game passes Lang::tr, and makes the question
 * again (same level, item and seed) when it comes back, so a change of
 * language while it was kept does not leave the old language's bytes. */
inline void make(uint8_t level, uint16_t item, uint32_t seed, Question& q, Lang::Words tr = Lang::asIs) {
    level = clampLevel(level);
    uint32_t s = seed == 0 ? 0x2545F491u : seed;
    const uint8_t rows = rowCount(level);
    if (item < rows) {
        uint16_t k = item;
        for (uint16_t i = 0; i < ROW_COUNT; ++i) {
            if (ROWS[i].level != level) continue;
            if (k-- == 0) {
                snprintf(q.text, TEXT_ROOM, "%s", tr(ROWS[i].question));
                for (uint8_t o = 0; o < 4; ++o) snprintf(q.options[o], OPTION_MAX, "%s", ROWS[i].options[o]);
                snprintf(q.fact, FACT_MAX, "%s", ROWS[i].fact);
                return;
            }
        }
    }
    uint8_t g = static_cast<uint8_t>((item - rows) % (generatedCount(level) ? generatedCount(level) : 1));
    if (level == 2) {
        uint8_t ans;
        if (g < 8) {
            ans = g;
            snprintf(q.text, TEXT_ROOM, tr("Which planet is %s from the Sun?"), tr(ORDINALS[g]));
        } else if (g < 15) {
            const uint8_t x = static_cast<uint8_t>(g - 8);
            ans = static_cast<uint8_t>(x + 1);
            snprintf(q.text, TEXT_ROOM, tr("Which planet comes next after %s?"), tr(PLANETS[x]));
        } else if (g < 22) {
            const uint8_t x = static_cast<uint8_t>(g - 15 + 1);
            ans = static_cast<uint8_t>(x - 1);
            snprintf(q.text, TEXT_ROOM, tr("Which planet is just nearer the Sun than %s?"), tr(PLANETS[x]));
        } else {
            const uint8_t x = static_cast<uint8_t>(g - 22);
            ans = static_cast<uint8_t>(x + 1);
            snprintf(q.text, TEXT_ROOM, tr("Which planet lies between %s and %s?"), tr(PLANETS[x]),
                     tr(PLANETS[x + 2]));
        }
        snprintf(q.options[0], OPTION_MAX, "%s", PLANETS[ans]);
        /* The neighbours are the mistakes: three planets within three places. */
        detail::fillWrong(q, PLANETS, 8, ans, s, [&](uint8_t c) { return detail::dist(c, ans) <= 3; });
        snprintf(q.fact, FACT_MAX, "%s",
                 Lang::key("In order: Mercury, Venus, Earth, Mars, Jupiter, Saturn, Uranus, Neptune."));
    } else if (level == 3) {
        const uint8_t ans = g;
        const uint8_t group = PLANET_GROUP[ans];
        /* Each written whole, so that a translation is a sentence. */
        static constexpr const char* WHAT[3] = {Lang::key("Which of these is a rocky planet?"),
                                                Lang::key("Which of these is a gas giant?"),
                                                Lang::key("Which of these is an ice giant?")};
        snprintf(q.text, TEXT_ROOM, "%s", tr(WHAT[group]));
        snprintf(q.options[0], OPTION_MAX, "%s", PLANETS[ans]);
        detail::fillWrong(q, PLANETS, 8, ans, s, [&](uint8_t c) { return PLANET_GROUP[c] != group; });
        snprintf(q.fact, FACT_MAX, "%s",
                 group == 0 ? Lang::key("Mercury, Venus, Earth and Mars are rocky. The four beyond are giants.")
                 : group == 1 ? Lang::key("Jupiter and Saturn are gas giants, mostly hydrogen and helium.")
                              : Lang::key("Uranus and Neptune are ice giants, with icy insides under their air."));
    } else if (level == 5) {
        uint8_t ans;
        if (g < 3) {
            const uint8_t x = static_cast<uint8_t>(g + 1);   // stratosphere..thermosphere
            ans = static_cast<uint8_t>(x + 1);
            snprintf(q.text, TEXT_ROOM, tr("Which layer of air is just above the %s?"), tr(LAYERS_LOWER[x]));
        } else {
            const uint8_t x = static_cast<uint8_t>(g - 3 + 1);   // stratosphere..exosphere
            ans = static_cast<uint8_t>(x - 1);
            snprintf(q.text, TEXT_ROOM, tr("Which layer of air is just below the %s?"), tr(LAYERS_LOWER[x]));
        }
        snprintf(q.options[0], OPTION_MAX, "%s", LAYERS[ans]);
        detail::fillWrong(q, LAYERS, 5, ans, s, [](uint8_t) { return true; });
        snprintf(q.fact, FACT_MAX, "%s",
                 Lang::key("From the ground up: troposphere, stratosphere, mesosphere, thermosphere, exosphere."));
    } else if (level == 6) {
        const bool longest = g < 5;
        const uint8_t ans = longest ? static_cast<uint8_t>(g + 3) : static_cast<uint8_t>(g - 5);
        snprintf(q.text, TEXT_ROOM, "%s",
                 longest ? tr("Which of these has the longest year?") : tr("Which of these has the shortest year?"));
        snprintf(q.options[0], OPTION_MAX, "%s", PLANETS[ans]);
        detail::fillWrong(q, PLANETS, 8, ans, s,
                          [&](uint8_t c) { return longest ? c < ans : c > ans; });
        snprintf(q.fact, FACT_MAX, "%s",
                 Lang::key("The further a planet is from the Sun, the longer its year: Neptune's is 165 of ours."));
    } else {
        make(level, 0, seed, q, tr);
    }
}

}  // namespace SpaceCourse
