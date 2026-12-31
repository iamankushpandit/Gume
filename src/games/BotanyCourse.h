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

/* WHAT BOTANY TEACHES, LEVEL BY LEVEL.
 *
 * A whole course in sixteen levels, each building on the last, so that a
 * player who has climbed them all has met every idea a young learner is
 * expected to understand about plants:
 *
 *   1  Parts of a plant      naming roots, stem, leaf, flower, fruit, seed,
 *                            bud, petals, sepals, veins, bark, sap (and a
 *                            drawn plant with an arrow at one part)
 *   2  What each part does   the job of every part named in level 1
 *   3  What plants need      light, water, air, warmth, minerals, room --
 *                            and WHY each one, and what happens without it
 *   4  Seeds and growing     inside a seed, germination, seedlings, growing
 *                            at the tips, roots down and shoots up, rings
 *   5  Water's journey       root hairs, the tubes in the stem, leaf holes,
 *                            transpiration, wilting, water back to the air
 *   6  Making food           photosynthesis: light + water + carbon dioxide
 *                            -> sugar + oxygen; chlorophyll; starch
 *   7  Using food            respiration, day and night; where food is
 *                            stored -- tubers, bulbs, seeds, wood, fruit
 *   8  Flowers and pollen    stamen, stigma, ovary; pollinators and wind;
 *                            fertilisation; why it matters to us
 *   9  Fruits and seeds      the ovary becomes the fruit; ripening; seeds
 *                            on the wind, on water, in animals, on fur,
 *                            buried, and flung from bursting pods
 *  10  Life cycles           seed to seed; annuals, biennials, perennials;
 *                            bulbs, runners, cuttings; spores; seasons
 *  11  Plant groups          flowering plants, conifers, ferns, mosses: how
 *                            each makes new plants and how they differ;
 *                            what is NOT a plant (a mushroom)
 *  12  Plants and habitats   adaptations to desert, water, rainforest,
 *                            mountain, Arctic, bog, coast, woodland
 *  13  Food chains           producers, herbivores, decomposers, food webs;
 *                            the Sun's energy passed along
 *  14  Parts we eat          which part of each food a plant made
 *  15  Plants in our lives   cloth, paper, rubber, medicine, tea, sugar,
 *                            soil and climate; looking after plants
 *  16  Amazing plants        records and wonders, to finish on
 *
 * Four levels also GENERATE questions from tables. Level 1 draws a plant and
 * points an arrow at one of four parts; level 9 asks how a seed travels;
 * level 11 which group a plant is in; level 14 which part of a food we eat.
 * Each table entry names the answer and the answer it is most often MISTAKEN
 * for, which is always offered: a potato is offered as a root, Spanish moss
 * as a moss, a tree fern as a conifer.
 *
 * Every question carries its explanation: after an answer, right or wrong,
 * the screen says WHY in one or two lines, so a wrong answer still teaches.
 * Every written question is option 0 right, written that way so the table
 * cannot say a wrong thing by a transposed index; the game shuffles the
 * buttons. Every sentence has to fit the screen, in the same budgets as
 * Space: a question within three lines of 36 characters (25 in portrait,
 * and 17 beside the picture there), an option within 20, an explanation
 * within two lines of 48 (three of 36 in portrait).
 * test/host/botany_course_test.cpp checks all of it, holds every level to
 * 20..40 questions, and checks that no question offers the same answer twice.
 *
 * Pure C++, no Arduino. Randomness comes in as a number. */
namespace BotanyCourse {

constexpr uint8_t LEVEL_COUNT = 16;

struct Level {
    const char* name;
};

inline constexpr Level LEVELS[LEVEL_COUNT] = {
    {Lang::key("Parts of a plant")},    {Lang::key("What each part does")}, {Lang::key("What plants need")},  {Lang::key("Seeds and growing")},
    {Lang::key("Water's journey")},     {Lang::key("Making food")},         {Lang::key("Using food")},        {Lang::key("Flowers and pollen")},
    {Lang::key("Fruits and seeds")},    {Lang::key("Life cycles")},         {Lang::key("Plant groups")},      {Lang::key("Plants and habitats")},
    {Lang::key("Food chains")},         {Lang::key("Parts we eat")},        {Lang::key("Plants in our lives")}, {Lang::key("Amazing plants")},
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

/* One written question. options[0] is the answer; `why` is said after it. */
struct Row {
    uint8_t level;
    const char* question;
    const char* options[4];
    const char* why;
};

inline constexpr Row ROWS[] = {
    // ---- 1. Parts of a plant: the names ----
    {1, Lang::key("Which part holds a plant in the soil?"), {Lang::key("The roots"), Lang::key("The leaves"), Lang::key("The petals"), Lang::key("The flower")},
     Lang::key("Roots grip the soil, so wind and rain cannot pull the plant away.")},
    {1, Lang::key("Which part of a plant is usually green and flat?"), {Lang::key("The leaf"), Lang::key("The root"), Lang::key("The seed"), Lang::key("The stem")},
     Lang::key("Leaves are flat and wide to catch as much sunlight as they can.")},
    {1, Lang::key("Which part of a plant makes the seeds?"), {Lang::key("The flower"), Lang::key("The root"), Lang::key("The leaf"), Lang::key("The stem")},
     Lang::key("A flower's job is to make seeds, so that new plants can grow.")},
    {1, Lang::key("Which part holds a plant up?"), {Lang::key("The stem"), Lang::key("The root"), Lang::key("The petal"), Lang::key("The seed")},
     Lang::key("The stem holds the leaves and flowers up towards the light.")},
    {1, Lang::key("Which part of a plant grows under the ground?"), {Lang::key("The roots"), Lang::key("The flower"), Lang::key("The leaves"), Lang::key("The fruit")},
     Lang::key("Most roots grow down into the dark soil, away from the light.")},
    {1, Lang::key("What is the trunk of a tree?"), {Lang::key("Its stem"), Lang::key("Its root"), Lang::key("Its leaf"), Lang::key("Its flower")},
     Lang::key("A tree's trunk is its stem, grown thick and hard with wood.")},
    {1, Lang::key("What are the coloured parts of a flower called?"), {Lang::key("Petals"), Lang::key("Roots"), Lang::key("Seeds"), Lang::key("Stems")},
     Lang::key("Petals are the bright parts of a flower, often around its middle.")},
    {1, Lang::key("Which part grows from a flower and holds seeds?"), {Lang::key("The fruit"), Lang::key("The root"), Lang::key("The stem"), Lang::key("The leaf")},
     Lang::key("An apple is a fruit: it grew from a flower and has seeds inside.")},
    {1, Lang::key("What can grow into a whole new plant?"), {Lang::key("A seed"), Lang::key("A petal"), Lang::key("A pebble"), Lang::key("A thorn")},
     Lang::key("A seed holds a tiny young plant, and food for it to start growing.")},
    {1, Lang::key("What is a flower called before it opens?"), {Lang::key("A bud"), Lang::key("A seed"), Lang::key("A root"), Lang::key("A fruit")},
     Lang::key("A bud is a flower or a leaf still folded up, waiting to open.")},
    {1, Lang::key("What are the very thin hairs on a root called?"), {Lang::key("Root hairs"), Lang::key("Petals"), Lang::key("Thorns"), Lang::key("Buds")},
     Lang::key("Root hairs are tiny and grow in their thousands near the root's tip.")},
    {1, Lang::key("What joins a leaf to the stem?"), {Lang::key("The leaf stalk"), Lang::key("The petal"), Lang::key("The root"), Lang::key("The bud")},
     Lang::key("The leaf stalk holds the leaf out from the stem, into the light.")},
    {1, Lang::key("What are the lines you can see on a leaf?"), {Lang::key("Leaf veins"), Lang::key("Roots"), Lang::key("Hairs"), Lang::key("Cracks")},
     Lang::key("Veins are bundles of tiny tubes running all through the leaf.")},
    {1, Lang::key("What are the small green parts under a flower's petals?"), {Lang::key("Sepals"), Lang::key("Roots"), Lang::key("Seeds"), Lang::key("Pollen")},
     Lang::key("Sepals are usually green and leaf-like, just under the petals.")},
    {1, Lang::key("What is the hard outside of a tree trunk called?"), {Lang::key("Bark"), Lang::key("Sap"), Lang::key("Petals"), Lang::key("Pollen")},
     Lang::key("Bark is the tree's tough outer skin, covering the wood inside.")},
    {1, Lang::key("What is the tough skin around a seed called?"), {Lang::key("The seed coat"), Lang::key("The petal"), Lang::key("The bark"), Lang::key("The root")},
     Lang::key("The seed coat is a jacket that keeps the tiny plant inside safe.")},
    {1, Lang::key("What grows out from a tree's trunk?"), {Lang::key("Branches"), Lang::key("Roots"), Lang::key("Seeds"), Lang::key("Petals")},
     Lang::key("Branches are side stems: they grow out from the trunk and hold up leaves.")},
    {1, Lang::key("What is the juice inside a plant's stem called?"), {Lang::key("Sap"), Lang::key("Nectar"), Lang::key("Pollen"), Lang::key("Honey")},
     Lang::key("Sap is the water and food flowing through a plant's tubes.")},
    {1, Lang::key("What is the thin stem of a tulip often called?"), {Lang::key("Its stalk"), Lang::key("Its seeds"), Lang::key("Its bark"), Lang::key("Its root")},
     Lang::key("A thin, soft stem like a tulip's is often called a stalk.")},
    {1, Lang::key("Where on a plant would you find petals?"), {Lang::key("On the flower"), Lang::key("On the root"), Lang::key("On the bark"), Lang::key("On the seed")},
     Lang::key("Petals are part of the flower, so you only find them where it blooms.")},

    // ---- 2. What each part does ----
    {2, Lang::key("What do roots soak up from the soil?"), {Lang::key("Water"), Lang::key("Sunlight"), Lang::key("Seeds"), Lang::key("Sugar")},
     Lang::key("Roots soak up water, and minerals from the soil come in with it.")},
    {2, Lang::key("What do leaves catch to make food?"), {Lang::key("Sunlight"), Lang::key("Rain"), Lang::key("Soil"), Lang::key("Insects")},
     Lang::key("Leaves use the energy in sunlight to make the plant's food.")},
    {2, Lang::key("What does the stem carry up to the leaves?"), {Lang::key("Water"), Lang::key("Soil"), Lang::key("Seeds"), Lang::key("Petals")},
     Lang::key("Tiny tubes in the stem carry water from the roots up to the leaves.")},
    {2, Lang::key("What does the stem carry down from the leaves?"), {Lang::key("Food"), Lang::key("Soil"), Lang::key("Rain"), Lang::key("Pollen")},
     Lang::key("Sugar made in the leaves travels down to the roots, fruits and seeds.")},
    {2, Lang::key("Why are many flowers bright and sweet-smelling?"),
     {Lang::key("To bring insects"), Lang::key("To keep warm"), Lang::key("To drink water"), Lang::key("To scare birds")},
     Lang::key("Colour and scent tell bees and butterflies there is food here.")},
    {2, Lang::key("What sweet drink do flowers make for insects?"), {Lang::key("Nectar"), Lang::key("Sap"), Lang::key("Milk"), Lang::key("Juice")},
     Lang::key("Nectar pays insects to visit; bees make it into honey at the hive.")},
    {2, Lang::key("What job does a fruit do?"),
     {Lang::key("Protects the seeds"), Lang::key("Makes the food"), Lang::key("Drinks the water"), Lang::key("Holds the plant up")},
     Lang::key("A fruit wraps the seeds and helps them travel to a new place.")},
    {2, Lang::key("Where does a plant make most of its food?"),
     {Lang::key("In its leaves"), Lang::key("In its roots"), Lang::key("In its seeds"), Lang::key("In the soil")},
     Lang::key("Leaves are the plant's kitchen: food is made there from light, water, air.")},
    {2, Lang::key("Tiny holes in a leaf let what in and out?"), {Lang::key("Air"), Lang::key("Soil"), Lang::key("Seeds"), Lang::key("Insects")},
     Lang::key("The holes are called stomata. They open and close like little mouths.")},
    {2, Lang::key("What do a cactus's sharp spines do?"),
     {Lang::key("Keep animals off"), Lang::key("Make the seeds"), Lang::key("Catch sunlight"), Lang::key("Soak up rain")},
     Lang::key("Spines stop thirsty animals biting into the cactus to get its water.")},
    {2, Lang::key("What do petals do for a flower?"),
     {Lang::key("Attract insects"), Lang::key("Hold it in soil"), Lang::key("Carry water"), Lang::key("Make sugar")},
     Lang::key("Bright petals are a sign to insects: come and visit, there is food here.")},
    {2, Lang::key("What do root hairs do?"), {Lang::key("Soak up water"), Lang::key("Make seeds"), Lang::key("Catch light"), Lang::key("Attract bees")},
     Lang::key("Thousands of thin hairs give a root far more surface to drink through.")},
    {2, Lang::key("Why are most leaves thin and flat?"),
     {Lang::key("To catch more light"), Lang::key("To hold water in"), Lang::key("To scare animals"), Lang::key("To store seeds")},
     Lang::key("A thin, wide leaf lets light reach every part of it.")},
    {2, Lang::key("What do the veins in a leaf do?"),
     {Lang::key("Move water and food"), Lang::key("Make pollen"), Lang::key("Hold soil"), Lang::key("Make nectar")},
     Lang::key("Veins bring water into the leaf and carry the food it makes away.")},
    {2, Lang::key("What do sepals do?"), {Lang::key("Protect the bud"), Lang::key("Make the pollen"), Lang::key("Soak up water"), Lang::key("Make the food")},
     Lang::key("Before a flower opens, its sepals wrap round the bud and keep it safe.")},
    {2, Lang::key("What does bark do for a tree?"), {Lang::key("Protects it"), Lang::key("Makes its food"), Lang::key("Makes its seeds"), Lang::key("Drinks water")},
     Lang::key("Bark keeps out insects and germs, and stops the tree drying out.")},
    {2, Lang::key("Why do roots spread out so far?"),
     {Lang::key("To find water"), Lang::key("To catch light"), Lang::key("To make seeds"), Lang::key("To find insects")},
     Lang::key("Wide roots find more water and hold the plant firmly in the ground.")},
    {2, Lang::key("What does a tendril do for a climbing plant?"),
     {Lang::key("Grips onto things"), Lang::key("Makes food"), Lang::key("Drinks rain"), Lang::key("Holds seeds")},
     Lang::key("Tendrils wind round sticks and wires, so peas can climb to the light.")},
    {2, Lang::key("What do the prickles on a rose stem do?"),
     {Lang::key("Keep animals off"), Lang::key("Make food"), Lang::key("Catch rain"), Lang::key("Attract bees")},
     Lang::key("Sharp prickles stop animals eating the stems, and help a rose climb.")},
    {2, Lang::key("What does the waxy skin on a leaf do?"),
     {Lang::key("Keeps water in"), Lang::key("Makes pollen"), Lang::key("Catches insects"), Lang::key("Makes it heavy")},
     Lang::key("A thin layer of wax on the leaf stops it from drying out.")},
    {2, Lang::key("Which part takes in most of a plant's water?"),
     {Lang::key("The roots"), Lang::key("The flowers"), Lang::key("The leaves"), Lang::key("The fruit")},
     Lang::key("Water goes in through the roots, mostly near their growing tips.")},
    {2, Lang::key("Why do some plants have hairy leaves?"),
     {Lang::key("To keep water in"), Lang::key("To catch food"), Lang::key("To make seeds"), Lang::key("To grow faster")},
     Lang::key("Fine hairs keep still air on the leaf, so it loses less water.")},
    {2, Lang::key("What does a long stem do for a flower?"),
     {Lang::key("Holds it up high"), Lang::key("Makes its pollen"), Lang::key("Colours it"), Lang::key("Plants its seeds")},
     Lang::key("Held up high, flowers are easy for insects to find and wind to reach.")},
    {2, Lang::key("What does the tip of a root do as it grows?"),
     {Lang::key("Pushes through soil"), Lang::key("Makes flowers"), Lang::key("Catches light"), Lang::key("Makes nectar")},
     Lang::key("A tough cap on the root's tip protects it as it pushes through the soil.")},

    // ---- 3. What plants need, and why ----
    {3, Lang::key("Which of these do plants need to make food?"), {Lang::key("Sunlight"), Lang::key("Darkness"), Lang::key("Snow"), Lang::key("Sand")},
     Lang::key("Plants need light, water and air to make their food.")},
    {3, Lang::key("What happens to a plant with no water?"),
     {Lang::key("It wilts"), Lang::key("It grows faster"), Lang::key("It flowers"), Lang::key("It turns blue")},
     Lang::key("Without water a plant goes floppy, or wilts, and can die.")},
    {3, Lang::key("Which gas do plants take in to make food?"), {Lang::key("Carbon dioxide"), Lang::key("Oxygen"), Lang::key("Helium"), Lang::key("Smoke")},
     Lang::key("Plants take in carbon dioxide, the gas we breathe out, to make food.")},
    {3, Lang::key("What does soil give a plant?"), {Lang::key("Water and minerals"), Lang::key("Sunlight"), Lang::key("Pollen"), Lang::key("Nectar")},
     Lang::key("Soil holds water and the minerals a plant needs to grow strong.")},
    {3, Lang::key("A plant kept in a dark cupboard turns what colour?"),
     {Lang::key("Pale yellow"), Lang::key("Bright green"), Lang::key("Deep blue"), Lang::key("Bright red")},
     Lang::key("Without light a plant cannot make its green colouring, so it goes pale.")},
    {3, Lang::key("Which way does a plant on a windowsill lean?"),
     {Lang::key("Towards the light"), Lang::key("Away from light"), Lang::key("Down to the floor"), Lang::key("It never leans")},
     Lang::key("Shoots bend towards the light so their leaves can catch more of it.")},
    {3, Lang::key("Can a plant grow without any soil?"), {Lang::key("Yes, in water"), Lang::key("No, never"), Lang::key("Only in sand"), Lang::key("Only in snow")},
     Lang::key("Some plants grow with their roots in water that has minerals added.")},
    {3, Lang::key("Where do wild plants get their water?"),
     {Lang::key("From rain"), Lang::key("From sunlight"), Lang::key("From wind"), Lang::key("From rocks")},
     Lang::key("Rain soaks into the soil, and roots drink it up from there.")},
    {3, Lang::key("Which of these can a plant make itself?"), {Lang::key("Sugar"), Lang::key("Light"), Lang::key("Water"), Lang::key("Air")},
     Lang::key("Plants make their own sugar from light, water and air.")},
    {3, Lang::key("Why do gardeners add compost to soil?"),
     {Lang::key("To feed the plants"), Lang::key("To keep birds off"), Lang::key("To make it dry"), Lang::key("To make it cold")},
     Lang::key("Compost is rotted plants and food scraps, full of minerals for plants.")},
    {3, Lang::key("Which of these does a plant use water for?"),
     {Lang::key("Making food"), Lang::key("Making noise"), Lang::key("Catching insects"), Lang::key("Making soil")},
     Lang::key("Water is part of the recipe for food, and it keeps the plant's cells firm.")},
    {3, Lang::key("Why does a wilted plant stand up after watering?"),
     {Lang::key("Its cells fill up"), Lang::key("It grows bones"), Lang::key("The Sun lifts it"), Lang::key("The soil pushes it")},
     Lang::key("Water fills the plant's cells and makes them firm, like air in a balloon.")},
    {3, Lang::key("What happens to most plants in soil that is always soaked?"),
     {Lang::key("Their roots rot"), Lang::key("They grow faster"), Lang::key("They float away"), Lang::key("They turn blue")},
     Lang::key("Roots need air too. In soggy soil they cannot breathe, and they rot.")},
    {3, Lang::key("Why do roots need air in the soil?"), {Lang::key("To breathe"), Lang::key("To make sugar"), Lang::key("To make pollen"), Lang::key("To keep warm")},
     Lang::key("Every living cell breathes, roots too. Air sits in the gaps in the soil.")},
    {3, Lang::key("Why do plants need minerals from the soil?"),
     {Lang::key("To grow healthy"), Lang::key("To taste sweet"), Lang::key("To catch insects"), Lang::key("To make light")},
     Lang::key("Minerals such as nitrogen help a plant build new leaves, roots, flowers.")},
    {3, Lang::key("Why do plants grow slowly in winter?"),
     {Lang::key("It is cold and dark"), Lang::key("They are hungry"), Lang::key("There is no air"), Lang::key("The soil is gone")},
     Lang::key("Cold slows a plant down, and short days give it less light for food.")},
    {3, Lang::key("Why do gardeners space seedlings apart?"),
     {Lang::key("So each gets light"), Lang::key("To look neat"), Lang::key("To keep them warm"), Lang::key("So birds see them")},
     Lang::key("Crowded plants share out light, water and minerals, and all grow weak.")},
    {3, Lang::key("Why do weeds harm garden plants?"),
     {Lang::key("They take water"), Lang::key("They bite them"), Lang::key("They bring snow"), Lang::key("They are too loud")},
     Lang::key("Weeds grow fast and take the light, water and minerals others need.")},
    {3, Lang::key("Besides light and water, what do most plants need?"), {Lang::key("Warmth"), Lang::key("Salt"), Lang::key("Ice"), Lang::key("Smoke")},
     Lang::key("Most plants grow best when it is warm, and frost can kill tender ones.")},
    {3, Lang::key("How does air get into a leaf?"),
     {Lang::key("Through tiny holes"), Lang::key("Through its veins"), Lang::key("Through the soil"), Lang::key("It never does")},
     Lang::key("Air goes in and out through tiny holes, mostly under the leaf.")},
    {3, Lang::key("What does a plant need light for?"), {Lang::key("To make food"), Lang::key("To stay warm"), Lang::key("To see"), Lang::key("To drink")},
     Lang::key("Light is the energy a plant uses to make sugar in its leaves.")},
    {3, Lang::key("Why does a plant under a big tree grow badly?"),
     {Lang::key("It is in shade"), Lang::key("It is too wet"), Lang::key("It is too windy"), Lang::key("It is too tall")},
     Lang::key("The tree's leaves catch the light first, leaving little for below.")},
    {3, Lang::key("Why should a plant pot have a hole in its bottom?"),
     {Lang::key("So water drains out"), Lang::key("So air gets out"), Lang::key("So worms get in"), Lang::key("So it is lighter")},
     Lang::key("Spare water runs out, so the roots do not sit in water and rot.")},
    {3, Lang::key("Which mineral helps plants grow green leaves?"), {Lang::key("Nitrogen"), Lang::key("Gold"), Lang::key("Salt"), Lang::key("Sugar")},
     Lang::key("Plants need nitrogen to build leaves; without it, leaves turn yellow.")},

    // ---- 4. Seeds and growing ----
    {4, Lang::key("What does a seed need to start growing?"),
     {Lang::key("Water and warmth"), Lang::key("Bright light"), Lang::key("Salt"), Lang::key("Strong wind")},
     Lang::key("Most seeds wake up when they are warm and wet; many need no light yet.")},
    {4, Lang::key("What is it called when a seed starts to grow?"),
     {Lang::key("Germination"), Lang::key("Pollination"), Lang::key("Photosynthesis"), Lang::key("Wilting")},
     Lang::key("In germination the seed splits open and a tiny root pushes out.")},
    {4, Lang::key("What comes out of a seed first?"), {Lang::key("The root"), Lang::key("The flower"), Lang::key("The fruit"), Lang::key("The bud")},
     Lang::key("The root comes out first, to hold on and to find water.")},
    {4, Lang::key("What is a young plant just out of its seed called?"), {Lang::key("A seedling"), Lang::key("A bud"), Lang::key("A fruit"), Lang::key("A petal")},
     Lang::key("A seedling is a young plant with its very first leaves.")},
    {4, Lang::key("What grows from an acorn?"), {Lang::key("An oak tree"), Lang::key("An apple tree"), Lang::key("A pine tree"), Lang::key("A sunflower")},
     Lang::key("Every huge oak tree started as one small acorn.")},
    {4, Lang::key("Which way do roots grow, however a seed is planted?"), {Lang::key("Down"), Lang::key("Up"), Lang::key("Sideways"), Lang::key("In circles")},
     Lang::key("Roots can sense gravity, so they always turn to grow downwards.")},
    {4, Lang::key("Which way do shoots grow from a seed?"), {Lang::key("Up"), Lang::key("Down"), Lang::key("Sideways"), Lang::key("In circles")},
     Lang::key("Shoots grow up, away from gravity and towards the light.")},
    {4, Lang::key("How long can some seeds wait before they grow?"),
     {Lang::key("Many years"), Lang::key("One hour"), Lang::key("One minute"), Lang::key("Not a moment")},
     Lang::key("Some seeds stay asleep for years, until the soil is warm and wet.")},
    {4, Lang::key("What is inside a seed?"), {Lang::key("A tiny plant"), Lang::key("Only water"), Lang::key("A small insect"), Lang::key("Nothing at all")},
     Lang::key("Inside is a tiny plant, with a store of food to start it off.")},
    {4, Lang::key("What feeds a seedling before its leaves open?"), {Lang::key("Food in the seed"), Lang::key("Soil"), Lang::key("Rain"), Lang::key("Sunlight")},
     Lang::key("The seed holds a packed lunch of starch or oil for the young plant.")},
    {4, Lang::key("What are a bean seed's two fat halves?"), {Lang::key("Seed leaves"), Lang::key("Petals"), Lang::key("Roots"), Lang::key("Buds")},
     Lang::key("Seed leaves are full of stored food for the young plant.")},
    {4, Lang::key("Does a seed need light to sprout?"), {Lang::key("Many do not"), Lang::key("Yes, always"), Lang::key("Only red light"), Lang::key("Only moonlight")},
     Lang::key("Many seeds sprout in dark soil, though some tiny ones need light.")},
    {4, Lang::key("Where on a plant do new cells make it longer?"),
     {Lang::key("At its tips"), Lang::key("In the middle"), Lang::key("Only in the root"), Lang::key("In the soil")},
     Lang::key("New cells are made at the tips of shoots and roots, so plants grow there.")},
    {4, Lang::key("If you mark a tree trunk, what happens to the mark over the years?"),
     {Lang::key("Stays at one height"), Lang::key("Moves up"), Lang::key("Moves down"), Lang::key("Grows bigger leaves")},
     Lang::key("Trees grow taller only at their tips, so a mark stays where it was.")},
    {4, Lang::key("What makes a tree trunk get thicker?"),
     {Lang::key("A new ring each year"), Lang::key("Water in the bark"), Lang::key("Leaves falling"), Lang::key("Soil climbing up")},
     Lang::key("Every year a thin layer of new wood grows under the bark: a ring.")},
    {4, Lang::key("How can you tell a tree's age once it is cut down?"),
     {Lang::key("Count its rings"), Lang::key("Count its leaves"), Lang::key("Measure its roots"), Lang::key("Weigh it")},
     Lang::key("Most trees add one ring of wood every year, so the rings count years.")},
    {4, Lang::key("What does a seed take in first when it starts to grow?"), {Lang::key("Water"), Lang::key("Sunlight"), Lang::key("Sugar"), Lang::key("Pollen")},
     Lang::key("A seed soaks up water and swells, which splits its coat open.")},
    {4, Lang::key("Why should you not plant a seed too deep?"),
     {Lang::key("Its food runs out"), Lang::key("It gets too hot"), Lang::key("Worms eat it"), Lang::key("It turns to sand")},
     Lang::key("A seedling lives on its seed's food until it reaches the light.")},
    {4, Lang::key("Which way does a shoot grow in a dark box with one hole?"),
     {Lang::key("Towards the hole"), Lang::key("Away from the hole"), Lang::key("Straight down"), Lang::key("Round in circles")},
     Lang::key("Shoots bend towards light, even through a maze to a small hole.")},
    {4, Lang::key("Turn a sprouting bean on its side. Which way does its root turn?"),
     {Lang::key("Down again"), Lang::key("Up"), Lang::key("Sideways"), Lang::key("It stops growing")},
     Lang::key("Roots sense gravity and curve until they grow downwards again.")},
    {4, Lang::key("What grows first from a sunflower seed?"),
     {Lang::key("Roots and leaves"), Lang::key("The flower"), Lang::key("The seeds"), Lang::key("The fruit")},
     Lang::key("A plant needs roots and leaves to feed itself before it can flower.")},
    {4, Lang::key("Why do seeds sprout better in warm soil than cold?"),
     {Lang::key("Warmth wakes them"), Lang::key("Snow feeds them"), Lang::key("Worms like it"), Lang::key("The Sun pulls them")},
     Lang::key("Warmth speeds up the living work inside a seed, so it wakes and grows.")},
    {4, Lang::key("Why are seeds dry when they are sold in packets?"),
     {Lang::key("So they stay asleep"), Lang::key("So they taste nice"), Lang::key("So they float"), Lang::key("So they are heavy")},
     Lang::key("Dry seeds cannot start growing, so they keep until they are watered.")},
    {4, Lang::key("Why does a seedling turn green once it reaches light?"),
     {Lang::key("It makes chlorophyll"), Lang::key("It gets painted"), Lang::key("It is cold"), Lang::key("It eats grass")},
     Lang::key("In the light it makes green chlorophyll and starts feeding itself.")},

    // ---- 5. Water's journey ----
    {5, Lang::key("Where does water get into a plant?"),
     {Lang::key("Through root hairs"), Lang::key("Through petals"), Lang::key("Through flowers"), Lang::key("Through bark")},
     Lang::key("Water soaks in through the root hairs, near the tips of the roots.")},
    {5, Lang::key("What carries water up the stem?"), {Lang::key("Tiny tubes"), Lang::key("Little pumps"), Lang::key("Worms"), Lang::key("Air bubbles")},
     Lang::key("A stem is full of thin tubes, like a bundle of drinking straws.")},
    {5, Lang::key("Where does most of a plant's water leave it?"),
     {Lang::key("Through its leaves"), Lang::key("Through its roots"), Lang::key("Through flowers"), Lang::key("Through its seeds")},
     Lang::key("Water escapes as vapour through the tiny holes in the leaves.")},
    {5, Lang::key("What is water escaping from leaves called?"),
     {Lang::key("Transpiration"), Lang::key("Pollination"), Lang::key("Germination"), Lang::key("Photosynthesis")},
     Lang::key("Transpiration is water leaving the leaves as an invisible gas.")},
    {5, Lang::key("What pulls water up a tall tree?"),
     {Lang::key("Water leaving leaves"), Lang::key("The bark squeezing"), Lang::key("The wind blowing"), Lang::key("Birds on top")},
     Lang::key("As water leaves the leaves, it tugs the water behind it up, like a straw.")},
    {5, Lang::key("Put a white flower in coloured water. What happens?"),
     {Lang::key("It changes colour"), Lang::key("It turns to stone"), Lang::key("It melts"), Lang::key("Nothing ever")},
     Lang::key("Coloured water travels up the stem's tubes, all the way to the petals.")},
    {5, Lang::key("On which day does a plant lose water fastest?"),
     {Lang::key("Hot, dry and windy"), Lang::key("Cold and still"), Lang::key("Wet and foggy"), Lang::key("Dark and damp")},
     Lang::key("Heat, wind and dry air carry water out of the leaves faster.")},
    {5, Lang::key("Why do plants wilt on a hot day?"),
     {Lang::key("They lose water fast"), Lang::key("They are tired"), Lang::key("They are too cold"), Lang::key("They are asleep")},
     Lang::key("Leaves lose water faster than the roots can drink, so the plant flops.")},
    {5, Lang::key("What do a leaf's tiny holes do when it is short of water?"),
     {Lang::key("They close"), Lang::key("They open wide"), Lang::key("They get bigger"), Lang::key("They make water")},
     Lang::key("Closed holes save water, though they also stop air getting in.")},
    {5, Lang::key("Where are most of a leaf's tiny holes?"),
     {Lang::key("On the underside"), Lang::key("On the top"), Lang::key("On the edges"), Lang::key("On the stalk")},
     Lang::key("Underneath, the holes are shaded from the Sun, so less water escapes.")},
    {5, Lang::key("How does water leaving the leaves help a plant?"),
     {Lang::key("It cools the plant"), Lang::key("It makes it heavy"), Lang::key("It feeds insects"), Lang::key("It makes it sweet")},
     Lang::key("Like sweat on your skin, water leaving the leaves cools them down.")},
    {5, Lang::key("What travels up the stem with the water from the roots?"),
     {Lang::key("Minerals"), Lang::key("Sugar"), Lang::key("Pollen"), Lang::key("Seeds")},
     Lang::key("Minerals from the soil ride up in the water to every part of the plant.")},
    {5, Lang::key("Where does the water that plants lose go?"),
     {Lang::key("Into the air"), Lang::key("Into the Sun"), Lang::key("Into space"), Lang::key("Down to the roots")},
     Lang::key("It becomes water vapour in the air, and later it can fall as rain.")},
    {5, Lang::key("How do big forests help to make rain?"),
     {Lang::key("Trees give off water"), Lang::key("Trees are tall"), Lang::key("Trees are noisy"), Lang::key("Trees are green")},
     Lang::key("Forest trees give out so much water vapour that it helps form clouds.")},
    {5, Lang::key("How much water can a big tree lose on a hot day?"),
     {Lang::key("Hundreds of litres"), Lang::key("One cupful"), Lang::key("One drop"), Lang::key("None at all")},
     Lang::key("A large tree can give off hundreds of litres of water on a summer day.")},
    {5, Lang::key("Stand celery in coloured water, then cut it. What do you see?"),
     {Lang::key("Coloured dots"), Lang::key("Green stripes"), Lang::key("A seed"), Lang::key("Nothing at all")},
     Lang::key("The coloured dots are the tubes that carried the water up the stalk.")},
    {5, Lang::key("What happens to a plant whose roots are cut off?"),
     {Lang::key("It soon wilts"), Lang::key("It grows more"), Lang::key("It flowers"), Lang::key("It turns blue")},
     Lang::key("With no roots, nothing can take water in, and the leaves soon wilt.")},
    {5, Lang::key("Why do cut flowers last longer in water?"),
     {Lang::key("Their stems drink it"), Lang::key("The vase is cold"), Lang::key("Water is food"), Lang::key("Water stops bugs")},
     Lang::key("The cut stem keeps drinking water, so the petals stay firm.")},
    {5, Lang::key("Why do roots grow towards damp soil?"),
     {Lang::key("To find a drink"), Lang::key("To find light"), Lang::key("To find bugs"), Lang::key("To keep warm")},
     Lang::key("Roots grow more on the side where the soil is damp, so they find water.")},
    {5, Lang::key("Why do houseplants need less water in winter?"),
     {Lang::key("They use less"), Lang::key("They are frozen"), Lang::key("They grow faster"), Lang::key("They hate water")},
     Lang::key("In cool, dim weather a plant grows slowly and loses less water.")},
    {5, Lang::key("What keeps a soft, green stem standing up?"),
     {Lang::key("Water inside it"), Lang::key("Bones"), Lang::key("Air bubbles"), Lang::key("Sand")},
     Lang::key("Soft stems stay upright because their cells are full of water.")},
    {5, Lang::key("Tie a clear bag over a leaf in the Sun. What forms inside?"),
     {Lang::key("Drops of water"), Lang::key("Pollen"), Lang::key("Sugar"), Lang::key("Dust")},
     Lang::key("Water vapour from the leaf turns back into drops on the bag.")},

    // ---- 6. Making food ----
    {6, Lang::key("What do plants make their food from?"),
     {Lang::key("Light, water and air"), Lang::key("Soil only"), Lang::key("Insects"), Lang::key("Rocks")},
     Lang::key("Leaves join water and carbon dioxide using the energy in sunlight.")},
    {6, Lang::key("What is it called when plants make food from light?"),
     {Lang::key("Photosynthesis"), Lang::key("Germination"), Lang::key("Pollination"), Lang::key("Evaporation")},
     Lang::key("Photosynthesis is how plants make sugar from light, water and air.")},
    {6, Lang::key("What does 'photo' in photosynthesis mean?"), {Lang::key("Light"), Lang::key("Water"), Lang::key("Leaf"), Lang::key("Food")},
     Lang::key("'Photo' means light, and 'synthesis' means putting together.")},
    {6, Lang::key("What makes leaves green?"), {Lang::key("Chlorophyll"), Lang::key("Water"), Lang::key("Soil"), Lang::key("Sunlight")},
     Lang::key("Chlorophyll is the green stuff in leaves that catches sunlight.")},
    {6, Lang::key("Which gas do plants give out that we breathe in?"),
     {Lang::key("Oxygen"), Lang::key("Carbon dioxide"), Lang::key("Smoke"), Lang::key("Helium")},
     Lang::key("Plants give out oxygen as they make food, and we breathe it in.")},
    {6, Lang::key("What food do leaves make?"), {Lang::key("Sugar"), Lang::key("Salt"), Lang::key("Butter"), Lang::key("Bread")},
     Lang::key("Leaves make sugar. The plant grows with it and stores some as starch.")},
    {6, Lang::key("What is the sugar a leaf makes called?"), {Lang::key("Glucose"), Lang::key("Salt"), Lang::key("Vinegar"), Lang::key("Pepper")},
     Lang::key("Glucose is the sugar. The plant can turn it into starch, oils and wood.")},
    {6, Lang::key("When can a plant make its food?"),
     {Lang::key("When it is light"), Lang::key("Only at night"), Lang::key("Only in winter"), Lang::key("Never")},
     Lang::key("Photosynthesis needs light, so it stops when the Sun goes down.")},
    {6, Lang::key("Why do many leaves turn red and gold in autumn?"),
     {Lang::key("The green fades"), Lang::key("They get sunburnt"), Lang::key("Birds paint them"), Lang::key("They catch a cold")},
     Lang::key("Green chlorophyll breaks down so yellows show; many leaves also make new reds.")},
    {6, Lang::key("What do plants need from sunlight?"), {Lang::key("Energy"), Lang::key("Water"), Lang::key("Soil"), Lang::key("Seeds")},
     Lang::key("Sunlight is the energy that powers a plant's food-making.")},
    {6, Lang::key("What are the tiny green parts in leaf cells called?"),
     {Lang::key("Chloroplasts"), Lang::key("Root hairs"), Lang::key("Petals"), Lang::key("Pollen grains")},
     Lang::key("Chloroplasts are where a leaf turns light, water and air into sugar.")},
    {6, Lang::key("What does a plant turn spare sugar into for storing?"), {Lang::key("Starch"), Lang::key("Salt"), Lang::key("Pollen"), Lang::key("Wax")},
     Lang::key("Starch is many sugars joined up, a store the plant can use later.")},
    {6, Lang::key("Which colour of light do leaves use least?"), {Lang::key("Green"), Lang::key("Red"), Lang::key("Blue"), Lang::key("Violet")},
     Lang::key("Leaves reflect more green light than red or blue, so they look green.")},
    {6, Lang::key("Where does most of the stuff in a tree's wood come from?"),
     {Lang::key("From the air"), Lang::key("From the soil"), Lang::key("From worms"), Lang::key("From the Sun")},
     Lang::key("Most of a tree is built from carbon dioxide it took from the air!")},
    {6, Lang::key("What happens to food-making on a cloudy day?"),
     {Lang::key("It slows down"), Lang::key("It speeds up"), Lang::key("It stops for ever"), Lang::key("It turns blue")},
     Lang::key("Less light means less energy, so the leaf makes food more slowly.")},
    {6, Lang::key("Why do plants not need to eat like animals?"),
     {Lang::key("They make their food"), Lang::key("They are not hungry"), Lang::key("They eat soil"), Lang::key("They eat rain")},
     Lang::key("Plants make food from light, so they never need a meal.")},
    {6, Lang::key("Which part of a cactus makes its food?"),
     {Lang::key("Its green stem"), Lang::key("Its spines"), Lang::key("Its roots"), Lang::key("Its flowers")},
     Lang::key("A cactus's leaves are spines, so its fat green stem makes the food.")},
    {6, Lang::key("Why is it good for us that plants make oxygen?"),
     {Lang::key("We breathe it"), Lang::key("It smells nice"), Lang::key("It is tasty"), Lang::key("It makes rain")},
     Lang::key("Much of the oxygen we breathe was made by plants and tiny sea algae.")},
    {6, Lang::key("Why do leaves spread out without covering each other?"),
     {Lang::key("So all get light"), Lang::key("To look nice"), Lang::key("To keep dry"), Lang::key("To hide seeds")},
     Lang::key("Leaves spread out so few sit in another's shade, catching more light.")},
    {6, Lang::key("Why does a pond plant give off bubbles in sunlight?"),
     {Lang::key("It makes oxygen"), Lang::key("It is boiling"), Lang::key("Fish breathe out"), Lang::key("It is wet")},
     Lang::key("The bubbles are oxygen, made as the plant uses light to make food.")},
    {6, Lang::key("Which of these is NOT needed to make food in a leaf?"),
     {Lang::key("Soil"), Lang::key("Light"), Lang::key("Water"), Lang::key("Carbon dioxide")},
     Lang::key("Leaves make food from light, water and carbon dioxide; soil gives minerals.")},
    {6, Lang::key("Why are leaves at the top of a plant so useful?"),
     {Lang::key("They get most light"), Lang::key("They are the oldest"), Lang::key("They hold water"), Lang::key("They make seeds")},
     Lang::key("High leaves are not shaded, so they catch the most light for food.")},

    // ---- 7. Using food: respiration and stores ----
    {7, Lang::key("Do plants breathe?"), {Lang::key("Yes, all the time"), Lang::key("No, never"), Lang::key("Only at night"), Lang::key("Only in winter")},
     Lang::key("Like us, every living plant cell uses oxygen to get energy from food.")},
    {7, Lang::key("What do plants use oxygen for?"),
     {Lang::key("Getting energy"), Lang::key("Making colour"), Lang::key("Making pollen"), Lang::key("Floating")},
     Lang::key("Plants break down sugar with oxygen to get energy, just as we do.")},
    {7, Lang::key("What gas does a plant give out at night?"), {Lang::key("Carbon dioxide"), Lang::key("Oxygen"), Lang::key("Helium"), Lang::key("Steam")},
     Lang::key("In the dark no food is made, so it gives out carbon dioxide, not oxygen.")},
    {7, Lang::key("What is it called when living things use food for energy?"),
     {Lang::key("Respiration"), Lang::key("Pollination"), Lang::key("Germination"), Lang::key("Evaporation")},
     Lang::key("Respiration happens in every living cell, day and night.")},
    {7, Lang::key("Photosynthesis makes food. What does respiration do?"),
     {Lang::key("Uses the food"), Lang::key("Makes more food"), Lang::key("Makes pollen"), Lang::key("Drinks water")},
     Lang::key("Respiration lets out the energy stored in sugar, so the plant can live.")},
    {7, Lang::key("In daylight, which gas does a leaf give out most?"),
     {Lang::key("Oxygen"), Lang::key("Carbon dioxide"), Lang::key("Smoke"), Lang::key("Helium")},
     Lang::key("By day food-making makes more oxygen than the plant uses, so it goes out.")},
    {7, Lang::key("What does a plant use its energy for?"), {Lang::key("Growing"), Lang::key("Sleeping"), Lang::key("Shouting"), Lang::key("Walking")},
     Lang::key("Energy from food builds new cells, roots, leaves, flowers and seeds.")},
    {7, Lang::key("Where does a potato plant store its food?"),
     {Lang::key("In its potatoes"), Lang::key("In its flowers"), Lang::key("In its leaves"), Lang::key("In the air")},
     Lang::key("Potatoes are underground stores of food for growing again next year.")},
    {7, Lang::key("What food is stored in a potato?"), {Lang::key("Starch"), Lang::key("Salt"), Lang::key("Butter"), Lang::key("Honey")},
     Lang::key("Most of a potato is starch: sugar packed away for the plant.")},
    {7, Lang::key("What food do nuts and sunflower seeds store?"), {Lang::key("Oil"), Lang::key("Salt"), Lang::key("Sand"), Lang::key("Smoke")},
     Lang::key("Many seeds pack in oil, which holds lots of energy in a small space.")},
    {7, Lang::key("Why can tulips grow so fast in spring?"),
     {Lang::key("Food in their bulb"), Lang::key("Warm snow"), Lang::key("Bees push them"), Lang::key("They eat insects")},
     Lang::key("A bulb stores last year's food, so the shoot can grow up quickly.")},
    {7, Lang::key("Why do roots need food sent from the leaves?"),
     {Lang::key("They cannot make it"), Lang::key("To make them sweet"), Lang::key("To feed worms"), Lang::key("To make pollen")},
     Lang::key("Roots are in the dark, so food made in the leaves is sent down to them.")},
    {7, Lang::key("Why does a carrot store food in its root?"),
     {Lang::key("To flower next year"), Lang::key("To feed rabbits"), Lang::key("To keep warm"), Lang::key("To be heavy")},
     Lang::key("A carrot grows leaves one year and uses its store to flower the next.")},
    {7, Lang::key("What happens to the food stored in a sprouting seed?"),
     {Lang::key("It is used up"), Lang::key("It grows bigger"), Lang::key("It turns to soil"), Lang::key("It turns to pollen")},
     Lang::key("The young plant uses it for energy until its leaves can make more.")},
    {7, Lang::key("Where does a maple tree keep food over winter?"),
     {Lang::key("In its wood"), Lang::key("In its leaves"), Lang::key("In its flowers"), Lang::key("In the snow")},
     Lang::key("Starch stored in the wood turns into sugary sap in early spring.")},
    {7, Lang::key("Which living things use respiration?"),
     {Lang::key("All of them"), Lang::key("Only animals"), Lang::key("Only plants"), Lang::key("Only people")},
     Lang::key("Plants, animals and tiny living things all get energy by respiration.")},
    {7, Lang::key("Where does sugar cane store its sugar?"),
     {Lang::key("In its stems"), Lang::key("In its flowers"), Lang::key("In its roots"), Lang::key("In its seeds")},
     Lang::key("Sugar cane stores sugar in its tall stems, and we squeeze it out.")},
    {7, Lang::key("Why are seeds such good food for animals?"),
     {Lang::key("They store food"), Lang::key("They are colourful"), Lang::key("They are soft"), Lang::key("They grow fast")},
     Lang::key("A seed is packed with food for its young plant, so it feeds animals too.")},
    {7, Lang::key("What happens to a plant left in the dark for weeks?"),
     {Lang::key("It uses up its food"), Lang::key("It grows stronger"), Lang::key("It turns red"), Lang::key("It flowers")},
     Lang::key("With no light it cannot make food, so it uses its stores and weakens.")},
    {7, Lang::key("Why does fruit taste sweet when it is ripe?"),
     {Lang::key("Starch became sugar"), Lang::key("Bees made it sweet"), Lang::key("Rain fell on it"), Lang::key("Salt was added")},
     Lang::key("As fruit ripens, its starch turns to sugar, which tempts animals.")},
    {7, Lang::key("Does a plant breathe in the daytime too?"),
     {Lang::key("Yes, day and night"), Lang::key("No, only at night"), Lang::key("No, never"), Lang::key("Only on Sundays")},
     Lang::key("Respiration never stops; by day food-making simply hides it.")},
    {7, Lang::key("Why does an old, sprouting potato go soft and wrinkly?"),
     {Lang::key("Its food is used up"), Lang::key("It is too cold"), Lang::key("It drank too much"), Lang::key("It is sunburnt")},
     Lang::key("The new shoots live on the potato's stored food, so it shrinks.")},

    // ---- 8. Flowers and pollen ----
    {8, Lang::key("What is the yellow dust in a flower called?"), {Lang::key("Pollen"), Lang::key("Nectar"), Lang::key("Sap"), Lang::key("Sand")},
     Lang::key("Pollen has to reach a stigma, often on another flower, before seeds grow.")},
    {8, Lang::key("Which of these carries pollen from flower to flower?"),
     {Lang::key("A bee"), Lang::key("A snail"), Lang::key("A worm"), Lang::key("A spider")},
     Lang::key("A bee picks up pollen as it visits flower after flower.")},
    {8, Lang::key("What is moving pollen between flowers called?"),
     {Lang::key("Pollination"), Lang::key("Germination"), Lang::key("Photosynthesis"), Lang::key("Watering")},
     Lang::key("Pollination is what lets a flower make seeds.")},
    {8, Lang::key("Which plant's pollen is carried by the wind?"), {Lang::key("Grass"), Lang::key("Sunflower"), Lang::key("Rose"), Lang::key("Daisy")},
     Lang::key("Grasses have small, plain flowers: they need the wind, not insects.")},
    {8, Lang::key("What do bees collect from flowers?"),
     {Lang::key("Nectar and pollen"), Lang::key("Water and soil"), Lang::key("Leaves and twigs"), Lang::key("Seeds and fruit")},
     Lang::key("Bees drink nectar for energy and carry pollen home to feed their young.")},
    {8, Lang::key("Which part of a flower makes pollen?"), {Lang::key("The stamens"), Lang::key("The petals"), Lang::key("The sepals"), Lang::key("The stem")},
     Lang::key("Stamens are thin stalks, each topped with a pollen-making bag.")},
    {8, Lang::key("Which sticky part of a flower catches pollen?"),
     {Lang::key("The stigma"), Lang::key("The stamen"), Lang::key("The petal"), Lang::key("The sepal")},
     Lang::key("Pollen sticks to the stigma, at the top of the flower's middle part.")},
    {8, Lang::key("Where in a flower do the seeds form?"),
     {Lang::key("In the ovary"), Lang::key("In the petals"), Lang::key("In the stamens"), Lang::key("In the stem")},
     Lang::key("The ovary at the flower's base holds ovules that become seeds.")},
    {8, Lang::key("What does pollen do once it lands on a stigma?"),
     {Lang::key("Grows a tube down"), Lang::key("Turns into a seed"), Lang::key("Flies away"), Lang::key("Becomes nectar")},
     Lang::key("It grows a tiny tube down to an ovule, so the two can join.")},
    {8, Lang::key("What is it called when pollen joins with an ovule?"),
     {Lang::key("Fertilisation"), Lang::key("Germination"), Lang::key("Evaporation"), Lang::key("Respiration")},
     Lang::key("After fertilisation, the ovule grows into a seed.")},
    {8, Lang::key("What happens to the petals after pollination?"),
     {Lang::key("They fall off"), Lang::key("They grow bigger"), Lang::key("They turn to seeds"), Lang::key("They make nectar")},
     Lang::key("The petals' job is done, so they wither and drop.")},
    {8, Lang::key("Why are flowers that use the wind often plain?"),
     {Lang::key("No need for insects"), Lang::key("They are shy"), Lang::key("They are young"), Lang::key("They are sick")},
     Lang::key("Wind does not look at colours, so grasses need no bright petals.")},
    {8, Lang::key("Why do plants that use the wind make so much pollen?"),
     {Lang::key("Most is lost"), Lang::key("To feed bees"), Lang::key("To look pretty"), Lang::key("To make it rain")},
     Lang::key("The wind scatters pollen everywhere; only a little reaches a flower.")},
    {8, Lang::key("Which pollen gives people hay fever most?"),
     {Lang::key("Wind-blown pollen"), Lang::key("Pollen in honey"), Lang::key("Heavy pollen"), Lang::key("No pollen at all")},
     Lang::key("Light, wind-blown pollen from grasses and trees floats into our noses.")},
    {8, Lang::key("Which animal visits flowers at night?"), {Lang::key("Moths"), Lang::key("Snails"), Lang::key("Worms"), Lang::key("Fish")},
     Lang::key("Night flowers are often pale and sweet-smelling, so moths find them.")},
    {8, Lang::key("Which bird drinks nectar and carries pollen?"), {Lang::key("Hummingbird"), Lang::key("Penguin"), Lang::key("Owl"), Lang::key("Ostrich")},
     Lang::key("Hummingbirds hover at flowers and get pollen on their heads as they drink.")},
    {8, Lang::key("Which kind of light can bees see that we cannot?"), {Lang::key("Ultraviolet"), Lang::key("Black"), Lang::key("Grey"), Lang::key("Brown")},
     Lang::key("Many flowers have ultraviolet lines that guide bees to the nectar.")},
    {8, Lang::key("Why is it best when pollen reaches a different plant?"),
     {Lang::key("Stronger seedlings"), Lang::key("Bigger petals"), Lang::key("More nectar"), Lang::key("Fewer seeds")},
     Lang::key("Seeds from two parents get a mix of both, which often makes them stronger.")},
    {8, Lang::key("What would happen to many fruits without bees?"),
     {Lang::key("Far fewer fruits"), Lang::key("More fruits"), Lang::key("Bigger fruits"), Lang::key("No change")},
     Lang::key("Apples, strawberries and many crops need insects to pollinate them.")},
    {8, Lang::key("Why do some flowers smell of rotten meat?"),
     {Lang::key("To attract flies"), Lang::key("To scare bees"), Lang::key("To keep warm"), Lang::key("To drink water")},
     Lang::key("Flies love rotting smells, so these flowers get flies to carry pollen.")},
    {8, Lang::key("What happens if a flower is never pollinated?"),
     {Lang::key("It makes no seeds"), Lang::key("It grows taller"), Lang::key("It turns blue"), Lang::key("It makes more seeds")},
     Lang::key("Without pollen reaching its stigma, a flower cannot make seeds.")},
    {8, Lang::key("Why is a bee's body so hairy?"),
     {Lang::key("Pollen sticks to it"), Lang::key("To keep it wet"), Lang::key("To look scary"), Lang::key("To help it swim")},
     Lang::key("Its fuzzy hairs pick up pollen at one flower and drop it at the next.")},
    {8, Lang::key("What is a sunflower's big head really?"),
     {Lang::key("Hundreds of flowers"), Lang::key("One big flower"), Lang::key("A big seed"), Lang::key("A leaf")},
     Lang::key("Each tiny floret in its middle is a flower that can make one seed.")},
    {8, Lang::key("What does a butterfly use to drink nectar?"),
     {Lang::key("A long tongue"), Lang::key("Its wings"), Lang::key("Its feet"), Lang::key("Its eyes")},
     Lang::key("A butterfly's tongue uncoils like a long straw to reach deep nectar.")},

    // ---- 9. Fruits and seeds ----
    {9, Lang::key("Why do some seed pods burst open?"),
     {Lang::key("To fling seeds away"), Lang::key("To scare birds"), Lang::key("To drink water"), Lang::key("To make a noise")},
     Lang::key("A bursting pod throws its seeds away from the parent plant.")},
    {9, Lang::key("Why is it good for seeds to travel far?"),
     {Lang::key("Room to grow"), Lang::key("To keep warm"), Lang::key("To meet insects"), Lang::key("To find salt")},
     Lang::key("Far from its parent, a seedling gets its own light and water.")},
    {9, Lang::key("What does a flower's ovary become?"), {Lang::key("A fruit"), Lang::key("A root"), Lang::key("A leaf"), Lang::key("A petal")},
     Lang::key("After pollination the ovary swells and ripens into a fruit round the seeds.")},
    {9, Lang::key("Which of these is a fruit to a scientist?"),
     {Lang::key("A pea pod"), Lang::key("A carrot"), Lang::key("A celery stick"), Lang::key("A lettuce leaf")},
     Lang::key("A pea pod grew from a flower and holds seeds, so it is a fruit.")},
    {9, Lang::key("Why are many ripe fruits bright and sweet?"),
     {Lang::key("So animals eat them"), Lang::key("To scare birds"), Lang::key("To keep warm"), Lang::key("To grow bigger")},
     Lang::key("Animals eat the fruit and carry the seeds away to drop somewhere new.")},
    {9, Lang::key("Why are unripe fruits green and sour?"),
     {Lang::key("Seeds are not ready"), Lang::key("They are sad"), Lang::key("They are old"), Lang::key("They are cold")},
     Lang::key("Sour, green fruit says 'not yet', so animals wait until seeds are ready.")},
    {9, Lang::key("Which fruit has its seeds on the outside?"), {Lang::key("Strawberry"), Lang::key("Apple"), Lang::key("Orange"), Lang::key("Cherry")},
     Lang::key("Each little pip on a strawberry is really a tiny fruit with a seed.")},
    {9, Lang::key("How many seeds does a cherry have?"), {Lang::key("One"), Lang::key("Hundreds"), Lang::key("None"), Lang::key("Ten")},
     Lang::key("A cherry has one seed, inside its hard stone.")},
    {9, Lang::key("Why do some plants make thousands of seeds?"),
     {Lang::key("Most never grow"), Lang::key("To feed the soil"), Lang::key("To look pretty"), Lang::key("To make it rain")},
     Lang::key("Most seeds are eaten or land in bad places, so lots are needed.")},
    {9, Lang::key("What is the fruit of an oak tree?"), {Lang::key("An acorn"), Lang::key("A cone"), Lang::key("A berry"), Lang::key("A pod")},
     Lang::key("An acorn is the oak's fruit, with one big seed inside its shell.")},
    {9, Lang::key("What is a hazelnut?"), {Lang::key("A fruit with a shell"), Lang::key("A root"), Lang::key("A flower bud"), Lang::key("A leaf")},
     Lang::key("A nut is a fruit with a hard, woody shell around one seed.")},
    {9, Lang::key("Why do seeds that fall under their parent grow badly?"),
     {Lang::key("It is too shady"), Lang::key("It is too hot"), Lang::key("They are too big"), Lang::key("Birds sit on them")},
     Lang::key("The parent's leaves take the light and its roots take the water.")},

    // ---- 10. Life cycles ----
    {10, Lang::key("Which is the right order?"),
     {Lang::key("Seed, sprout, flower"), Lang::key("Flower, seed, sprout"), Lang::key("Sprout, seed, flower"), Lang::key("Seed, flower, sprout")},
     Lang::key("A seed sprouts, grows into a plant, flowers, and makes new seeds.")},
    {10, Lang::key("What comes after a flower in a plant's life?"),
     {Lang::key("Fruit and seeds"), Lang::key("Roots"), Lang::key("The first leaf"), Lang::key("Germination")},
     Lang::key("Once a flower has been pollinated, it makes fruit with seeds inside.")},
    {10, Lang::key("What is a plant that lives for just one year called?"),
     {Lang::key("An annual"), Lang::key("A perennial"), Lang::key("A biennial"), Lang::key("An evergreen")},
     Lang::key("Annuals like sunflowers grow, flower, seed and die in one year.")},
    {10, Lang::key("What is a plant that lives for many years called?"),
     {Lang::key("A perennial"), Lang::key("An annual"), Lang::key("A biennial"), Lang::key("A seedling")},
     Lang::key("Trees and many garden plants are perennials, living year after year.")},
    {10, Lang::key("What is a plant that lives for two years called?"),
     {Lang::key("A biennial"), Lang::key("An annual"), Lang::key("A perennial"), Lang::key("A seedling")},
     Lang::key("Biennials like carrots grow leaves in year one and flower in year two.")},
    {10, Lang::key("An annual plant dies in winter. What carries on?"),
     {Lang::key("Its seeds"), Lang::key("Its petals"), Lang::key("Its leaves"), Lang::key("Its stem")},
     Lang::key("Seeds rest through the cold and grow into new plants in spring.")},
    {10, Lang::key("How do tulips and daffodils last through winter?"),
     {Lang::key("As bulbs underground"), Lang::key("As seeds on the wind"), Lang::key("As open flowers"), Lang::key("As green leaves")},
     Lang::key("A bulb is a short stem wrapped in fleshy leaves full of food.")},
    {10, Lang::key("Which of these can grow a new plant with no seed?"),
     {Lang::key("A potato"), Lang::key("A petal"), Lang::key("A pebble"), Lang::key("A dead leaf")},
     Lang::key("Plant a potato and its eyes grow shoots: a new plant, with no seed.")},
    {10, Lang::key("What does a strawberry plant's runner do?"),
     {Lang::key("Grows a new plant"), Lang::key("Catches flies"), Lang::key("Makes nectar"), Lang::key("Holds fruit up")},
     Lang::key("Runners creep along the ground and root where they touch soil.")},
    {10, Lang::key("Put a cut shoot in water. What can happen?"),
     {Lang::key("It grows roots"), Lang::key("It turns to seed"), Lang::key("It flowers at once"), Lang::key("It turns to wood")},
     Lang::key("Many shoots grow roots in water: a new plant, just like the old one.")},
    {10, Lang::key("How do ferns make new plants?"), {Lang::key("With spores"), Lang::key("With seeds"), Lang::key("With flowers"), Lang::key("With fruit")},
     Lang::key("Spores are tiny specks, finer than dust, made under a fern's fronds.")},
    {10, Lang::key("Where does a fern keep its spores?"),
     {Lang::key("Under its fronds"), Lang::key("In its flowers"), Lang::key("In its fruit"), Lang::key("In its roots")},
     Lang::key("Turn a fern frond over and you may see brown dots full of spores.")},
    {10, Lang::key("Why do many trees drop their leaves in autumn?"),
     {Lang::key("To save water"), Lang::key("To feed birds"), Lang::key("To make room"), Lang::key("To keep warm")},
     Lang::key("Frozen soil gives roots no water, and bare trees lose very little.")},
    {10, Lang::key("What happens to a bare tree in spring?"),
     {Lang::key("New leaves open"), Lang::key("It drops leaves"), Lang::key("It makes snow"), Lang::key("It falls asleep")},
     Lang::key("Buds made last summer open into new leaves when it warms up.")},
    {10, Lang::key("How do many plants know when to flower?"),
     {Lang::key("By the day length"), Lang::key("By counting rain"), Lang::key("By the Moon"), Lang::key("By bee songs")},
     Lang::key("Many plants sense how long the days are, and flower in the right season.")},
    {10, Lang::key("Why do some seeds need cold before they sprout?"),
     {Lang::key("To wait for spring"), Lang::key("To stay fresh"), Lang::key("To kill bugs"), Lang::key("To make them sweet")},
     Lang::key("A cold spell tells the seed winter has passed, so it sprouts in spring.")},
    {10, Lang::key("Why do gardeners collect seeds in autumn?"),
     {Lang::key("To sow next year"), Lang::key("To paint them"), Lang::key("To feed snails"), Lang::key("To make them grow")},
     Lang::key("Dry seeds can be kept all winter and sown again in spring.")},
    {10, Lang::key("Is a tree with no leaves in winter still alive?"),
     {Lang::key("Yes, it is resting"), Lang::key("No, it is dead"), Lang::key("Only its leaves"), Lang::key("Only at night")},
     Lang::key("Bare trees are resting, with buds ready to open in spring.")},
    {10, Lang::key("After a bean flower is pollinated, what grows?"),
     {Lang::key("A pod of beans"), Lang::key("A root"), Lang::key("A new leaf"), Lang::key("A bulb")},
     Lang::key("The flower's ovary becomes a pod, with new bean seeds inside.")},
    {10, Lang::key("When does a plant's life cycle start again?"),
     {Lang::key("When its seeds grow"), Lang::key("When it wilts"), Lang::key("When it rains"), Lang::key("When it is cut")},
     Lang::key("New seeds sprout, and seed, plant, flower, seed goes round again.")},
    {10, Lang::key("What does a daffodil bulb grow each spring?"),
     {Lang::key("Leaves and a flower"), Lang::key("A potato"), Lang::key("A tree"), Lang::key("A pine cone")},
     Lang::key("Food stored in the bulb pushes up leaves and a flower early in spring.")},
    {10, Lang::key("What does a moss grow to spread its spores?"),
     {Lang::key("Little capsules"), Lang::key("Flowers"), Lang::key("Cones"), Lang::key("Fruits")},
     Lang::key("Tiny capsules on thin stalks let the spores out into the air.")},

    // ---- 11. Plant groups ----
    {11, Lang::key("Which plant has a tall, woody trunk?"), {Lang::key("A tree"), Lang::key("A grass"), Lang::key("A moss"), Lang::key("A fern")},
     Lang::key("Trees are the tallest plants, held up by one thick woody trunk.")},
    {11, Lang::key("What is a low, woody plant with many stems called?"), {Lang::key("A shrub"), Lang::key("A tree"), Lang::key("A moss"), Lang::key("A cactus")},
     Lang::key("Shrubs are woody like trees, but low, with many stems from the ground.")},
    {11, Lang::key("Which plant makes no flowers or seeds?"), {Lang::key("A fern"), Lang::key("A rose"), Lang::key("An apple tree"), Lang::key("A sunflower")},
     Lang::key("Ferns spread by spores: tiny specks under their fronds.")},
    {11, Lang::key("Which soft, low plant grows like a green carpet?"), {Lang::key("Moss"), Lang::key("Cactus"), Lang::key("Oak"), Lang::key("Bamboo")},
     Lang::key("Mosses have no real roots and soak up water like a sponge.")},
    {11, Lang::key("Which of these is a kind of grass?"), {Lang::key("Bamboo"), Lang::key("Oak"), Lang::key("Fern"), Lang::key("Cactus")},
     Lang::key("Bamboo is a giant grass, and some kinds grow very fast.")},
    {11, Lang::key("Which trees keep their leaves all winter?"),
     {Lang::key("Evergreen trees"), Lang::key("Birch trees"), Lang::key("Maple trees"), Lang::key("Apple trees")},
     Lang::key("Pines and firs are evergreen: their needle leaves stay all year.")},
    {11, Lang::key("What are trees that drop their leaves in autumn called?"),
     {Lang::key("Deciduous"), Lang::key("Evergreen"), Lang::key("Cactus"), Lang::key("Mossy")},
     Lang::key("Oaks and maples are deciduous: they rest without leaves in winter.")},
    {11, Lang::key("What kind of plants are wheat, rice and corn?"), {Lang::key("Grasses"), Lang::key("Trees"), Lang::key("Ferns"), Lang::key("Mosses")},
     Lang::key("The grains in bread, rice and popcorn all come from grasses.")},
    {11, Lang::key("What do conifers grow their seeds in?"), {Lang::key("Cones"), Lang::key("Flowers"), Lang::key("Pods"), Lang::key("Bulbs")},
     Lang::key("Pines and firs have no flowers: seeds grow between the scales of cones.")},
    {11, Lang::key("Which is the biggest group of plants?"),
     {Lang::key("Flowering plants"), Lang::key("Mosses"), Lang::key("Ferns"), Lang::key("Conifers")},
     Lang::key("Most kinds of plant alive today grow flowers, from grasses to oaks.")},
    {11, Lang::key("Is a mushroom a plant?"),
     {Lang::key("No, it is a fungus"), Lang::key("Yes, a flower"), Lang::key("Yes, a fern"), Lang::key("Yes, a moss")},
     Lang::key("Mushrooms cannot make food from light. Fungi are a group of their own.")},
    {11, Lang::key("Why do mosses grow in damp places?"),
     {Lang::key("They need water"), Lang::key("They hate light"), Lang::key("They like cold"), Lang::key("They eat mud")},
     Lang::key("With no real roots or water tubes, mosses soak water in through leaves.")},
    {11, Lang::key("Which group has water tubes but makes no seeds?"),
     {Lang::key("Ferns"), Lang::key("Mosses"), Lang::key("Conifers"), Lang::key("Grasses")},
     Lang::key("Ferns have roots, stems and water tubes, but they make spores.")},
    {11, Lang::key("What makes a pine tree different from an oak?"),
     {Lang::key("Seeds grow in cones"), Lang::key("It is taller"), Lang::key("It has roots"), Lang::key("It is green")},
     Lang::key("Conifers make seeds in cones; oaks make them in flowers, as acorns.")},
    {11, Lang::key("Which kind of plant came first on land?"), {Lang::key("Moss-like plants"), Lang::key("Roses"), Lang::key("Apple trees"), Lang::key("Sunflowers")},
     Lang::key("Moss-like plants were among the first on land, long before flowers.")},
    {11, Lang::key("What are a pine tree's leaves called?"), {Lang::key("Needles"), Lang::key("Petals"), Lang::key("Spines"), Lang::key("Fronds")},
     Lang::key("Thin, waxy needles lose little water, so pines keep them all winter.")},
    {11, Lang::key("What is a fern's leaf called?"), {Lang::key("A frond"), Lang::key("A needle"), Lang::key("A petal"), Lang::key("A cone")},
     Lang::key("A fern frond uncurls from a tight coil called a fiddlehead.")},
    {11, Lang::key("Which of these is a climbing plant?"), {Lang::key("Ivy"), Lang::key("Oak"), Lang::key("Cactus"), Lang::key("Moss")},
     Lang::key("Ivy climbs walls and trees with tiny roots that cling on.")},

    // ---- 12. Plants and habitats ----
    {12, Lang::key("Which plant stores water in a thick stem?"), {Lang::key("A cactus"), Lang::key("A fern"), Lang::key("A moss"), Lang::key("A grass")},
     Lang::key("A cactus's thick stem stores water to last through dry times.")},
    {12, Lang::key("Where do most wild cacti grow?"), {Lang::key("In dry places"), Lang::key("In the sea"), Lang::key("On icebergs"), Lang::key("In caves")},
     Lang::key("Wild cacti grow in the Americas, mostly in hot, dry places.")},
    {12, Lang::key("Which plant has leaves that float on a pond?"),
     {Lang::key("A water lily"), Lang::key("A cactus"), Lang::key("An oak tree"), Lang::key("A pine tree")},
     Lang::key("A water lily's big round leaves float on top of the water.")},
    {12, Lang::key("Why are a cactus's leaves thin spines?"),
     {Lang::key("To lose less water"), Lang::key("To catch insects"), Lang::key("To make seeds"), Lang::key("To soak up rain")},
     Lang::key("Thin spines lose far less water than wide leaves would.")},
    {12, Lang::key("Why do cacti have wide, shallow roots?"),
     {Lang::key("To catch rain fast"), Lang::key("To reach lava"), Lang::key("To hold rocks"), Lang::key("To find worms")},
     Lang::key("Desert rain is rare, so wide roots soak it up before it dries away.")},
    {12, Lang::key("Why do water lily leaves float?"),
     {Lang::key("Air spaces inside"), Lang::key("They are frozen"), Lang::key("Fish hold them up"), Lang::key("They are plastic")},
     Lang::key("Air pockets inside the leaf and stalk keep it floating in the sun.")},
    {12, Lang::key("Where are a water lily leaf's tiny holes?"),
     {Lang::key("On top of the leaf"), Lang::key("Underneath it"), Lang::key("On its roots"), Lang::key("Nowhere")},
     Lang::key("Its underside is in the water, so its holes are on top, in the air.")},
    {12, Lang::key("Why do pine trees grow in a cone shape?"),
     {Lang::key("Snow slides off"), Lang::key("To look neat"), Lang::key("To catch birds"), Lang::key("To hide cones")},
     Lang::key("Sloping branches let heavy snow slide off before it can snap them.")},
    {12, Lang::key("Why do many rainforest leaves end in a long point?"),
     {Lang::key("Rain runs off"), Lang::key("To stab insects"), Lang::key("To catch light"), Lang::key("To look nice")},
     Lang::key("These drip tips let heavy rain run off quickly, so the leaf dries.")},
    {12, Lang::key("Why do vines climb up rainforest trees?"),
     {Lang::key("To reach the light"), Lang::key("To hide"), Lang::key("To eat the tree"), Lang::key("To keep cool")},
     Lang::key("The forest floor is dark, so climbers scramble up towards the light.")},
    {12, Lang::key("Why are mountain plants often small and low?"),
     {Lang::key("Out of the wind"), Lang::key("They are young"), Lang::key("They are lazy"), Lang::key("There is no room")},
     Lang::key("Hugging the ground keeps them out of the cold, strong winds.")},
    {12, Lang::key("Why do Arctic plants flower so quickly?"),
     {Lang::key("Summer is short"), Lang::key("Snow feeds them"), Lang::key("Bears help them"), Lang::key("It is dark")},
     Lang::key("The Arctic summer is short but light all day, so plants rush to flower.")},
    {12, Lang::key("Why do sundews catch insects?"),
     {Lang::key("Their soil is poor"), Lang::key("They hate insects"), Lang::key("To clean the air"), Lang::key("For fun")},
     Lang::key("Bog soil has few minerals, so sundews take them from the insects.")},
    {12, Lang::key("How does a mangrove tree live in salty water?"),
     {Lang::key("It gets rid of salt"), Lang::key("It drinks no water"), Lang::key("It eats fish"), Lang::key("It floats away")},
     Lang::key("Mangroves filter salt out at their roots, and some push it out of leaves.")},
    {12, Lang::key("Why do some desert plants open their leaf holes at night?"),
     {Lang::key("To save water"), Lang::key("To see the stars"), Lang::key("To sleep"), Lang::key("To scare bats")},
     Lang::key("Nights are cool, so less water escapes when the holes open then.")},
    {12, Lang::key("Why do desert flowers appear right after rain?"),
     {Lang::key("Seeds were waiting"), Lang::key("Rain is food"), Lang::key("Bees bring them"), Lang::key("The Sun is out")},
     Lang::key("Desert seeds can wait for years, then grow and flower fast after a storm.")},
    {12, Lang::key("Why do some plants have thick, fleshy leaves?"),
     {Lang::key("To store water"), Lang::key("To taste nice"), Lang::key("To catch light"), Lang::key("To scare cows")},
     Lang::key("Plants like aloe store water in fat leaves for dry times.")},
    {12, Lang::key("Why do trees on a windy coast lean one way?"),
     {Lang::key("The wind shapes them"), Lang::key("They are tired"), Lang::key("They are old"), Lang::key("Their roots slip")},
     Lang::key("Strong winds from one side bend and shape the trees as they grow.")},
    {12, Lang::key("Which habitat has the most kinds of plants?"),
     {Lang::key("Tropical rainforest"), Lang::key("Desert"), Lang::key("Arctic tundra"), Lang::key("Mountain top")},
     Lang::key("Warm, wet rainforests hold more kinds of plant than anywhere else.")},
    {12, Lang::key("Why do bluebells flower in early spring?"),
     {Lang::key("Before the shade"), Lang::key("Bees sleep late"), Lang::key("Snow helps them"), Lang::key("They like rain")},
     Lang::key("They flower before the trees' new leaves shade the forest floor.")},
    {12, Lang::key("Why do some trees in dry forests have thick bark?"),
     {Lang::key("To survive fires"), Lang::key("To store sugar"), Lang::key("To feed birds"), Lang::key("To keep wet")},
     Lang::key("Thick bark, like a cork oak's, shields the living wood from fire.")},
    {12, Lang::key("How do pond plants get air to their roots?"),
     {Lang::key("Air tubes in stems"), Lang::key("From the fish"), Lang::key("They need none"), Lang::key("From the mud")},
     Lang::key("Many water plants have spongy stems with air channels down to roots.")},
    {12, Lang::key("What is a plant's habitat?"),
     {Lang::key("Where it lives"), Lang::key("What it eats"), Lang::key("How old it is"), Lang::key("How tall it is")},
     Lang::key("A habitat gives a plant the light, water and soil it is suited to.")},
    {12, Lang::key("Why does a cactus die in a soggy pot?"),
     {Lang::key("Its roots rot"), Lang::key("It drowns its spines"), Lang::key("It gets too cold"), Lang::key("It grows too fast")},
     Lang::key("Cacti are made for dry soil; too much water makes their roots rot.")},

    // ---- 13. Food chains ----
    {13, Lang::key("Who eats food that plants made?"),
     {Lang::key("Almost every animal"), Lang::key("Only cows"), Lang::key("Nobody at all"), Lang::key("Only insects")},
     Lang::key("Even a lion eats animals that ate plants, so its food began in leaves.")},
    {13, Lang::key("What is a plant called in a food chain?"),
     {Lang::key("A producer"), Lang::key("A consumer"), Lang::key("A predator"), Lang::key("A decomposer")},
     Lang::key("Plants produce food from light, so food chains on land start with them.")},
    {13, Lang::key("What is an animal that eats only plants called?"),
     {Lang::key("A herbivore"), Lang::key("A carnivore"), Lang::key("A producer"), Lang::key("A decomposer")},
     Lang::key("Rabbits, cows and caterpillars are herbivores: they eat only plants.")},
    {13, Lang::key("Which of these is a herbivore?"), {Lang::key("A rabbit"), Lang::key("A fox"), Lang::key("An owl"), Lang::key("A shark")},
     Lang::key("A rabbit eats grass and leaves, and may then become food for a fox.")},
    {13, Lang::key("Where does the energy in a food chain first come from?"),
     {Lang::key("The Sun"), Lang::key("The soil"), Lang::key("The rain"), Lang::key("The Moon")},
     Lang::key("Plants catch the Sun's energy, and it passes on to each animal that eats.")},
    {13, Lang::key("In the chain grass, rabbit, fox, what eats the grass?"),
     {Lang::key("The rabbit"), Lang::key("The fox"), Lang::key("Nothing"), Lang::key("The Sun")},
     Lang::key("The rabbit eats the grass, and the fox eats the rabbit.")},
    {13, Lang::key("What breaks down dead leaves into soil?"),
     {Lang::key("Worms and fungi"), Lang::key("Rain alone"), Lang::key("Birds"), Lang::key("Sunlight")},
     Lang::key("Worms, fungi and tiny bacteria rot dead plants back into the soil.")},
    {13, Lang::key("What are living things that rot dead things called?"),
     {Lang::key("Decomposers"), Lang::key("Producers"), Lang::key("Herbivores"), Lang::key("Pollinators")},
     Lang::key("Decomposers recycle dead plants, so new plants can use their minerals.")},
    {13, Lang::key("What would happen to animals if all plants vanished?"),
     {Lang::key("They would starve"), Lang::key("They would grow"), Lang::key("Nothing at all"), Lang::key("They would fly")},
     Lang::key("With nothing to make food from sunlight, every food chain would break.")},
    {13, Lang::key("Which animal eats mostly bamboo?"), {Lang::key("Giant panda"), Lang::key("Lion"), Lang::key("Polar bear"), Lang::key("Shark")},
     Lang::key("Giant pandas spend about half of every day eating bamboo.")},
    {13, Lang::key("What eats the leaves in a garden?"), {Lang::key("Caterpillars"), Lang::key("Spiders"), Lang::key("Ladybirds"), Lang::key("Frogs")},
     Lang::key("Caterpillars munch leaves, and then birds eat the caterpillars.")},
    {13, Lang::key("What do aphids feed on?"), {Lang::key("Plant sap"), Lang::key("Other insects"), Lang::key("Soil"), Lang::key("Rain")},
     Lang::key("Aphids suck sugary sap from stems, and ladybirds eat the aphids.")},
    {13, Lang::key("How do some plants stop animals eating them?"),
     {Lang::key("Spines and poisons"), Lang::key("Running away"), Lang::key("Hiding at night"), Lang::key("Shouting")},
     Lang::key("Plants cannot run, so many have prickles, stings or bad tastes.")},
    {13, Lang::key("Why do nettles sting?"), {Lang::key("To stop animals"), Lang::key("To catch flies"), Lang::key("To drink"), Lang::key("To warm up")},
     Lang::key("Tiny hollow hairs inject a stinging liquid into anything that brushes them.")},
    {13, Lang::key("How do animals help plants?"),
     {Lang::key("Spread their seeds"), Lang::key("Give them light"), Lang::key("Make their food"), Lang::key("Water them daily")},
     Lang::key("Animals carry pollen and seeds, and their droppings add minerals to soil.")},
    {13, Lang::key("What do plants give to nearly every animal on Earth?"),
     {Lang::key("Food and oxygen"), Lang::key("Salt"), Lang::key("Light"), Lang::key("Warmth")},
     Lang::key("Food and oxygen: the two things nearly every animal needs to live.")},
    {13, Lang::key("What is a food web?"),
     {Lang::key("Many food chains"), Lang::key("One single animal"), Lang::key("A spider's web"), Lang::key("A shopping list")},
     Lang::key("Most animals eat more than one thing, so food chains join into a web.")},
    {13, Lang::key("What starts most food chains in the sea?"), {Lang::key("Tiny algae"), Lang::key("Sharks"), Lang::key("Whales"), Lang::key("Rocks")},
     Lang::key("Tiny floating algae use sunlight like plants, and feed sea animals.")},
    {13, Lang::key("Milk comes from cows. Where did its energy start?"),
     {Lang::key("Sunlight on grass"), Lang::key("Clouds"), Lang::key("Rocks"), Lang::key("Cheese")},
     Lang::key("Cows eat grass, so the milk's energy began as sunlight on grass.")},
    {13, Lang::key("A field mouse eats seeds. What might eat the mouse?"),
     {Lang::key("An owl"), Lang::key("A rabbit"), Lang::key("A sheep"), Lang::key("A butterfly")},
     Lang::key("Owls hunt mice, so even an owl's food began as seeds.")},
    {13, Lang::key("What happens to fallen leaves in a forest?"),
     {Lang::key("They rot into soil"), Lang::key("They turn to rock"), Lang::key("They fly away"), Lang::key("They grow again")},
     Lang::key("Rotting leaves feed the soil, and the trees take those minerals back.")},
    {13, Lang::key("Why are bees important for our food?"),
     {Lang::key("They pollinate crops"), Lang::key("They make bread"), Lang::key("They water crops"), Lang::key("They scare pests")},
     Lang::key("Many fruits and nuts we eat need bees to pollinate their flowers.")},

    // ---- 14. Parts we eat (written; the foods table adds the rest) ----
    {14, Lang::key("Which part of the rice plant do we eat?"), {Lang::key("The seeds"), Lang::key("The roots"), Lang::key("The leaves"), Lang::key("The flowers")},
     Lang::key("Each grain of rice is the seed of a rice grass plant.")},
    {14, Lang::key("What is a popcorn kernel?"), {Lang::key("A seed"), Lang::key("A root"), Lang::key("A flower"), Lang::key("A leaf")},
     Lang::key("Heated, the water in each corn seed turns to steam and bursts it open.")},
    {14, Lang::key("Which spice is the bark of a tree?"), {Lang::key("Cinnamon"), Lang::key("Cloves"), Lang::key("Pepper"), Lang::key("Salt")},
     Lang::key("Cinnamon is the dried inner bark of the cinnamon tree, rolled into sticks.")},
    {14, Lang::key("Which spice is a dried flower bud?"), {Lang::key("Cloves"), Lang::key("Cinnamon"), Lang::key("Ginger"), Lang::key("Salt")},
     Lang::key("Cloves are flower buds picked before they open, then dried.")},

    // ---- 15. Plants in our lives ----
    {15, Lang::key("What is cotton for clothes made from?"), {Lang::key("A plant"), Lang::key("A sheep"), Lang::key("A rock"), Lang::key("Oil")},
     Lang::key("Cotton is the fluffy fibre around the seeds of the cotton plant.")},
    {15, Lang::key("What do we make from the sap of maple trees?"), {Lang::key("Maple syrup"), Lang::key("Honey"), Lang::key("Jam"), Lang::key("Butter")},
     Lang::key("It takes about 40 litres of sap to make one litre of maple syrup.")},
    {15, Lang::key("Which of these do we get from plants?"), {Lang::key("Wood and paper"), Lang::key("Steel"), Lang::key("Glass"), Lang::key("Salt")},
     Lang::key("Wood, paper, cotton and many medicines all come from plants.")},
    {15, Lang::key("What is paper made from?"), {Lang::key("Wood"), Lang::key("Plastic"), Lang::key("Stone"), Lang::key("Wool")},
     Lang::key("Paper is made from wood: tree fibres mashed with water and pressed flat.")},
    {15, Lang::key("Where does natural rubber come from?"), {Lang::key("Tree sap"), Lang::key("Oil wells"), Lang::key("Rocks"), Lang::key("Animals")},
     Lang::key("Rubber trees ooze a milky sap called latex, which is made into rubber.")},
    {15, Lang::key("Which plant gives us linen cloth?"), {Lang::key("Flax"), Lang::key("Oak"), Lang::key("Cactus"), Lang::key("Moss")},
     Lang::key("Linen is woven from fibres in the stems of the flax plant.")},
    {15, Lang::key("What is cork made from?"), {Lang::key("Tree bark"), Lang::key("Rocks"), Lang::key("Plastic"), Lang::key("Leaves")},
     Lang::key("Cork is the bark of the cork oak, taken without cutting the tree down.")},
    {15, Lang::key("Where were many medicines first found?"), {Lang::key("In plants"), Lang::key("In rocks"), Lang::key("In clouds"), Lang::key("In sand")},
     Lang::key("Many medicines were first found in plants, and more are still found.")},
    {15, Lang::key("Why do people plant trees in cities?"),
     {Lang::key("Shade and clean air"), Lang::key("To make it noisy"), Lang::key("To make it hotter"), Lang::key("To scare birds")},
     Lang::key("Trees cool streets with shade and water vapour, and catch dust.")},
    {15, Lang::key("What do tree roots do on a hillside?"),
     {Lang::key("Hold the soil"), Lang::key("Make it slippery"), Lang::key("Push it down"), Lang::key("Eat the rocks")},
     Lang::key("Roots bind the soil, so heavy rain does not wash the hillside away.")},
    {15, Lang::key("What is growing crops for food called?"), {Lang::key("Farming"), Lang::key("Fishing"), Lang::key("Mining"), Lang::key("Hunting")},
     Lang::key("Farming began about 10,000 years ago, when people first sowed seeds.")},
    {15, Lang::key("Which plant gives us most of the world's sugar?"),
     {Lang::key("Sugar cane"), Lang::key("Oak"), Lang::key("Rice"), Lang::key("Moss")},
     Lang::key("Most sugar comes from sugar cane stems; most of the rest from beet roots.")},
    {15, Lang::key("Which part of the tea bush makes tea?"), {Lang::key("Its leaves"), Lang::key("Its roots"), Lang::key("Its bark"), Lang::key("Its seeds")},
     Lang::key("Black and green tea are the dried leaves of the tea bush.")},
    {15, Lang::key("What is coffee made from?"), {Lang::key("Roasted seeds"), Lang::key("Dried leaves"), Lang::key("Roots"), Lang::key("Bark")},
     Lang::key("Coffee 'beans' are the roasted seeds of the coffee plant's berries.")},
    {15, Lang::key("Why is it best to leave wild flowers unpicked?"),
     {Lang::key("They need to seed"), Lang::key("They are heavy"), Lang::key("They will bite"), Lang::key("They run away")},
     Lang::key("Left alone, wild flowers make seeds and feed insects; picked, they cannot.")},
    {15, Lang::key("What can you do to help bees?"),
     {Lang::key("Grow flowers"), Lang::key("Pick all flowers"), Lang::key("Spray the weeds"), Lang::key("Cut all the grass")},
     Lang::key("Flowers full of nectar and pollen give bees the food they need.")},
    {15, Lang::key("What is compost made from?"),
     {Lang::key("Rotted plant scraps"), Lang::key("Sand and salt"), Lang::key("Plastic bags"), Lang::key("Old metal")},
     Lang::key("Peels, leaves and grass clippings rot down into rich food for soil.")},
    {15, Lang::key("Why is cutting down rainforests a problem?"),
     {Lang::key("Animals lose homes"), Lang::key("It makes more rain"), Lang::key("Trees grow back fast"), Lang::key("It cools the Earth")},
     Lang::key("Rainforests are home to many plants and animals found nowhere else.")},
    {15, Lang::key("Which gas that warms the Earth do trees soak up?"),
     {Lang::key("Carbon dioxide"), Lang::key("Oxygen"), Lang::key("Helium"), Lang::key("Nitrogen")},
     Lang::key("Trees lock the carbon away in their wood for many years.")},
    {15, Lang::key("Why do greenhouses help plants grow?"),
     {Lang::key("They stay warm"), Lang::key("They are dark"), Lang::key("They are windy"), Lang::key("They are noisy")},
     Lang::key("Glass lets sunlight in and keeps the warmth, so plants grow earlier.")},
    {15, Lang::key("What is a wooden table made from?"), {Lang::key("A tree's trunk"), Lang::key("A tree's leaves"), Lang::key("A tree's roots"), Lang::key("Its seeds")},
     Lang::key("Wood is the hard inside of a trunk, made of the stem's old water tubes.")},
    {15, Lang::key("What is chocolate made from?"), {Lang::key("Cacao seeds"), Lang::key("Coffee beans"), Lang::key("Peas"), Lang::key("Rice")},
     Lang::key("Chocolate is made from the seeds of the cacao tree, roasted and ground.")},

    // ---- 16. Amazing plants ----
    {16, Lang::key("What is the tallest kind of tree?"), {Lang::key("Coast redwood"), Lang::key("Oak"), Lang::key("Palm"), Lang::key("Apple")},
     Lang::key("Coast redwoods in California can grow over 100 metres tall.")},
    {16, Lang::key("Which plant catches and eats insects?"), {Lang::key("Venus flytrap"), Lang::key("Sunflower"), Lang::key("Daisy"), Lang::key("Grass")},
     Lang::key("Its leaves snap shut when an insect touches tiny hairs inside.")},
    {16, Lang::key("Which plant has the biggest single flower?"), {Lang::key("Rafflesia"), Lang::key("Sunflower"), Lang::key("Rose"), Lang::key("Tulip")},
     Lang::key("A rafflesia flower can be a metre wide, and smells of rotten meat.")},
    {16, Lang::key("Which plant folds its leaves when you touch them?"),
     {Lang::key("Sensitive plant"), Lang::key("Cactus"), Lang::key("Fern"), Lang::key("Moss")},
     Lang::key("Touch a sensitive plant and its little leaves fold shut in seconds.")},
    {16, Lang::key("How old can some trees live to be?"),
     {Lang::key("Thousands of years"), Lang::key("About ten years"), Lang::key("About a year"), Lang::key("About a week")},
     Lang::key("Some bristlecone pines are more than 4,000 years old.")},
    {16, Lang::key("Which plant grows fastest of all?"), {Lang::key("Bamboo"), Lang::key("Oak"), Lang::key("Cactus"), Lang::key("Moss")},
     Lang::key("Some bamboo can grow almost a metre in a single day.")},
    {16, Lang::key("Which plant has the biggest seed?"), {Lang::key("Coco de mer"), Lang::key("Coconut"), Lang::key("Avocado"), Lang::key("Mango")},
     Lang::key("A coco de mer seed can weigh about 17 kilograms, more than any other.")},
    {16, Lang::key("Which plant has floating leaves three metres wide?"),
     {Lang::key("Giant water lily"), Lang::key("Duckweed"), Lang::key("Clover"), Lang::key("Moss")},
     Lang::key("The giant water lily's round leaves are strong enough to hold up a cat.")},
    {16, Lang::key("Which flowering plant is smaller than a grain of rice?"),
     {Lang::key("Watermeal"), Lang::key("Daisy"), Lang::key("Clover"), Lang::key("Buttercup")},
     Lang::key("Watermeal floats on ponds, the smallest flowering plant on Earth.")},
    {16, Lang::key("Which giant flower, taller than a person, smells of rotting meat?"),
     {Lang::key("Titan arum"), Lang::key("Tulip"), Lang::key("Daisy"), Lang::key("Lily")},
     Lang::key("The titan arum's flower spike can grow about three metres tall.")},
    {16, Lang::key("Which is the biggest single tree on Earth?"),
     {Lang::key("Giant sequoia"), Lang::key("Oak"), Lang::key("Palm"), Lang::key("Willow")},
     Lang::key("A giant sequoia called General Sherman is the biggest tree by volume.")},
    {16, Lang::key("Which tree stores water in a huge fat trunk?"), {Lang::key("Baobab"), Lang::key("Pine"), Lang::key("Birch"), Lang::key("Willow")},
     Lang::key("A baobab can store thousands of litres of water for the dry season.")},
    {16, Lang::key("Which plant gave the idea for hook-and-loop fasteners?"),
     {Lang::key("Burdock"), Lang::key("Rose"), Lang::key("Tulip"), Lang::key("Daisy")},
     Lang::key("An inventor saw burdock burrs stuck to a dog's fur and copied the hooks.")},
    {16, Lang::key("Which plant traps insects in a slippery jug?"),
     {Lang::key("Pitcher plant"), Lang::key("Sunflower"), Lang::key("Cactus"), Lang::key("Fern")},
     Lang::key("Insects slide into the pitcher's pool of juices and cannot climb out.")},
    {16, Lang::key("Which plant can live with no soil, clinging to a branch?"),
     {Lang::key("Air plant"), Lang::key("Oak"), Lang::key("Carrot"), Lang::key("Potato")},
     Lang::key("Air plants take water and minerals from rain and the air.")},
    {16, Lang::key("Which tree's cones need a fire to let their seeds out?"),
     {Lang::key("Some pines"), Lang::key("Apple trees"), Lang::key("Oaks"), Lang::key("Palms")},
     Lang::key("Fire melts the resin sealing the cones, and seeds fall on fresh ash.")},
    {16, Lang::key("Which seed has sprouted after more than 1,000 years?"),
     {Lang::key("Lotus"), Lang::key("Apple"), Lang::key("Pea"), Lang::key("Bean")},
     Lang::key("Lotus seeds over a thousand years old have been grown into plants.")},
    {16, Lang::key("Which spice is a flower's dried stigmas?"), {Lang::key("Saffron"), Lang::key("Pepper"), Lang::key("Cinnamon"), Lang::key("Salt")},
     Lang::key("Saffron threads are picked by hand from crocus flowers, three each.")},
    {16, Lang::key("About how many kinds of plants do we know?"),
     {Lang::key("Over 350,000"), Lang::key("About 50"), Lang::key("About 1,000"), Lang::key("Exactly 7")},
     Lang::key("Scientists know about 380,000 kinds of plant, and find more every year.")},
    {16, Lang::key("Why can grass be mowed again and again?"),
     {Lang::key("It grows from below"), Lang::key("It has no leaves"), Lang::key("It is made of wood"), Lang::key("It is plastic")},
     Lang::key("Grass grows from near the ground, so cutting the tips does not stop it.")},
    {16, Lang::key("Which tree's leaves are a koala's food?"), {Lang::key("Eucalyptus"), Lang::key("Oak"), Lang::key("Pine"), Lang::key("Apple")},
     Lang::key("Eucalyptus leaves are tough and poisonous to most animals, not koalas.")},
    {16, Lang::key("Which tree's sap was used in early shop gum?"), {Lang::key("Sapodilla"), Lang::key("Oak"), Lang::key("Apple"), Lang::key("Willow")},
     Lang::key("Chicle, the sap of the sapodilla tree, was the base of early chewing gum.")},
};

constexpr uint16_t ROW_COUNT = sizeof(ROWS) / sizeof(ROWS[0]);

/* ---- Level 1's pictures: the drawn plant, with an arrow at one part ----
 * The four parts the picture shows, in the order BotanyGame draws its arrow
 * at them. Every picture question offers all four, so the wrong answers are
 * exactly the parts a player can confuse. */
constexpr uint8_t PICTURE_PARTS = 4;
constexpr const char* PICTURE_NAMES[PICTURE_PARTS] = {Lang::key("Flower"), Lang::key("Leaf"), Lang::key("Stem"), Lang::key("Root")};
constexpr const char* PICTURE_WHY[PICTURE_PARTS] = {
    Lang::key("The flower makes seeds. Its colours call insects to visit."),
    Lang::key("Leaves catch sunlight and use it to make the plant's food."),
    Lang::key("The stem holds the plant up and carries water to the leaves."),
    Lang::key("Roots hold the plant in the soil and drink up water."),
};
constexpr const char* PICTURE_QUESTION = Lang::key("What is the arrow pointing at?");

/* ---- Level 9: how does this seed travel? ---- */
enum Travel : uint8_t { WIND, WATER, EATEN, HOOKS, BURST, BURIED, TRAVEL_COUNT };
constexpr const char* TRAVEL_NAMES[TRAVEL_COUNT] = {Lang::key("On the wind"),       Lang::key("Floating on water"),
                                                    Lang::key("Eaten by animals"),  Lang::key("Hooked on fur"),
                                                    Lang::key("A pod bursts open"), Lang::key("Buried by animals")};

struct Seed {
    const char* name;  // plural, as the question says it: "dandelion seeds"
    Travel travel;
    Travel mistaken;   // what it is most often taken for; always offered
    const char* why;
    uint8_t never;     // bit per Travel that is half right, so never offered as wrong
};

constexpr Seed SEEDS[] = {
    {Lang::key("dandelion seeds"), WIND, HOOKS, Lang::key("Each seed has a fluffy parachute that floats away on the breeze.")},
    {Lang::key("sycamore seeds"), WIND, BURST, Lang::key("Each seed has a wing that spins like a helicopter as it falls.")},
    {Lang::key("thistle seeds"), WIND, HOOKS, Lang::key("Thistle seeds float on soft white down, sometimes a long way.")},
    {Lang::key("milkweed seeds"), WIND, HOOKS, Lang::key("The pod splits, but its silky seeds then drift away on the air."), 1u << BURST},
    {Lang::key("coconuts"), WATER, EATEN, Lang::key("A coconut's air-filled husk lets it float across the sea to a new beach.")},
    {Lang::key("mangrove seedlings"), WATER, BURIED, Lang::key("They drop into the sea and float until they lodge in mud.")},
    {Lang::key("blackberry seeds"), EATEN, HOOKS, Lang::key("Birds eat the berries, and the seeds come out in droppings far away.")},
    {Lang::key("cherry stones"), EATEN, BURST, Lang::key("Birds swallow cherries or carry them off, and drop the stone elsewhere.")},
    {Lang::key("holly seeds"), EATEN, HOOKS, Lang::key("Birds eat the red berries in winter and spread the seeds.")},
    {Lang::key("burdock burrs"), HOOKS, WIND, Lang::key("Burdock burrs have hooks that catch on fur and socks and ride away.")},
    {Lang::key("cleavers seeds"), HOOKS, WATER, Lang::key("Cleavers seeds are covered in tiny hooks that cling to fur.")},
    {Lang::key("acorns"), BURIED, WIND, Lang::key("Squirrels and jays bury acorns to eat later; forgotten ones can grow.")},
    {Lang::key("hazelnuts"), BURIED, BURST, Lang::key("Squirrels bury hazelnuts in the ground and forget many of them.")},
    {Lang::key("gorse seeds"), BURST, WIND, Lang::key("On hot days gorse pods dry, twist and snap, flinging their seeds.")},
    {Lang::key("balsam seeds"), BURST, HOOKS, Lang::key("Touch a ripe balsam pod and it bursts, firing seeds metres away.")},
    {Lang::key("lupin seeds"), BURST, WIND, Lang::key("Lupin pods dry and twist open, throwing their seeds away.")},
};
constexpr uint8_t SEED_COUNT = sizeof(SEEDS) / sizeof(SEEDS[0]);

/* Two answers too close to offer against each other: an animal that buries
 * a nut also eats some, so "Eaten" is never offered as wrong for a buried
 * seed, nor "Buried" for an eaten one. */
inline bool travelTooClose(Travel a, Travel b) {
    return (a == EATEN && b == BURIED) || (a == BURIED && b == EATEN);
}

/* ---- Level 11: which group is this plant in? ---- */
enum Group : uint8_t { FLOWERING, CONIFER, FERN, MOSS, GROUP_COUNT };
constexpr const char* GROUP_NAMES[GROUP_COUNT] = {Lang::key("A flowering plant"), Lang::key("A conifer"), Lang::key("A fern"), Lang::key("A moss")};

struct Member {
    const char* name;  // with its article: "an oak tree"
    Group group;
    const char* why;
};

constexpr Member MEMBERS[] = {
    {Lang::key("an oak tree"), FLOWERING, Lang::key("Oaks have small flowers, many in dangling catkins; their fruits are acorns.")},
    {Lang::key("grass"), FLOWERING, Lang::key("Grass has tiny, plain flowers that the wind pollinates.")},
    {Lang::key("an apple tree"), FLOWERING, Lang::key("Apple trees cover themselves in blossom, which becomes apples.")},
    {Lang::key("a cactus"), FLOWERING, Lang::key("Cacti grow bright flowers, often for just a short time.")},
    {Lang::key("a sunflower"), FLOWERING, Lang::key("Young sunflower heads turn to follow the Sun across the sky.")},
    {Lang::key("a rose"), FLOWERING, Lang::key("Roses are flowering plants; their red fruits are called hips.")},
    {Lang::key("Spanish moss"), FLOWERING, Lang::key("It is not a moss at all, but a flowering plant related to pineapples.")},
    {Lang::key("a pine tree"), CONIFER, Lang::key("Pine seeds grow under the scales of its woody cones.")},
    {Lang::key("a fir tree"), CONIFER, Lang::key("Fir trees carry their seeds in cones that stand upright on branches.")},
    {Lang::key("a redwood"), CONIFER, Lang::key("Redwoods are giant conifers, with cones only as big as an olive.")},
    {Lang::key("a yew tree"), CONIFER, Lang::key("A yew is a conifer: its red 'berry' is a fleshy cup round one seed.")},
    {Lang::key("bracken"), FERN, Lang::key("Bracken is a fern that covers hillsides, spreading by spores.")},
    {Lang::key("a tree fern"), FERN, Lang::key("A tree fern grows a trunk, but it makes spores, not seeds.")},
    {Lang::key("a maidenhair fern"), FERN, Lang::key("Its delicate fronds have brown spore dots under their edges.")},
    {Lang::key("sphagnum moss"), MOSS, Lang::key("Sphagnum moss soaks up many times its own weight in water.")},
    {Lang::key("haircap moss"), MOSS, Lang::key("Haircap moss grows tiny stalks with spore capsules on top.")},
};
constexpr uint8_t MEMBER_COUNT = sizeof(MEMBERS) / sizeof(MEMBERS[0]);

/* ---- Level 14: which part of this food do we eat? ---- */
enum Part : uint8_t { ROOT, STEM, LEAF, FLOWER, FRUIT, SEED, PART_COUNT };
constexpr const char* PART_NAMES[PART_COUNT] = {Lang::key("The root"), Lang::key("The stem"), Lang::key("The leaves"),
                                                Lang::key("The flower buds"), Lang::key("The fruit"), Lang::key("The seeds")};

struct Food {
    const char* name;   // with its article: "a carrot", "lettuce"
    Part part;
    Part mistaken;      // what it is most often taken for; always offered
    const char* why;
    uint8_t never;      // bit per Part we also eat of it, so never offered as wrong
};

/* We eat the seeds of a pumpkin, a tomato, a cucumber as well as the fruit,
 * so no fruit is ever offered "The seeds" as a wrong answer. */
constexpr uint8_t FRUIT_NEVER = 1u << SEED;

constexpr Food FOODS[] = {
    {Lang::key("a carrot"), ROOT, STEM, Lang::key("A carrot is a fat root that stores food for the plant.")},
    {Lang::key("a radish"), ROOT, FRUIT, Lang::key("A radish is a swollen root, crisp and peppery.")},
    {Lang::key("beetroot"), ROOT, FRUIT, Lang::key("Beetroot is a root, so red that it can stain your fingers.")},
    {Lang::key("a turnip"), ROOT, STEM, Lang::key("A turnip is a root that grows partly above the ground.")},
    {Lang::key("a sweet potato"), ROOT, STEM, Lang::key("A sweet potato is a swollen root, but a potato is a stem.")},
    {Lang::key("a potato"), STEM, ROOT, Lang::key("A potato is a swollen underground stem: its eyes sprout new shoots.")},
    {Lang::key("ginger"), STEM, ROOT, Lang::key("Ginger is an underground stem, though it looks like a root.")},
    {Lang::key("asparagus"), STEM, LEAF, Lang::key("Asparagus spears are young stems, picked as they push up in spring.")},
    {Lang::key("sugar cane"), STEM, LEAF, Lang::key("Sugar is squeezed out of the tall stems of sugar cane.")},
    {Lang::key("lettuce"), LEAF, STEM, Lang::key("Lettuce is a bunch of leaves, picked before the plant can flower.")},
    {Lang::key("spinach"), LEAF, FLOWER, Lang::key("Spinach leaves are picked young, while they are soft.")},
    {Lang::key("a cabbage"), LEAF, FLOWER, Lang::key("A cabbage is leaves wrapped tightly round each other in a ball.")},
    {Lang::key("mint"), LEAF, FLOWER, Lang::key("Mint leaves give toothpaste and sweets their cool taste.")},
    {Lang::key("an onion"), LEAF, ROOT, Lang::key("An onion's layers are fleshy leaves wrapped round a short stem."), 1u << STEM},
    {Lang::key("celery"), LEAF, STEM, Lang::key("A celery stick is a leaf stalk: the leaves grow at its top.")},
    {Lang::key("broccoli"), FLOWER, LEAF, Lang::key("Each little green bump on broccoli is a flower bud, not yet open."), 1u << STEM},
    {Lang::key("a cauliflower"), FLOWER, LEAF, Lang::key("A cauliflower's white head is a mass of tiny flower buds.")},
    {Lang::key("an artichoke"), FLOWER, FRUIT, Lang::key("An artichoke is a big flower bud. Left to grow, it opens purple.")},
    {Lang::key("a tomato"), FRUIT, LEAF, Lang::key("A tomato grows from a flower and is full of seeds, so it is a fruit."), FRUIT_NEVER},
    {Lang::key("a cucumber"), FRUIT, STEM, Lang::key("A cucumber grows from a yellow flower and holds seeds: a fruit."), FRUIT_NEVER},
    {Lang::key("a pumpkin"), FRUIT, ROOT, Lang::key("A pumpkin is a giant fruit: it grew from a flower and holds seeds."), FRUIT_NEVER},
    {Lang::key("a pepper plant"), FRUIT, STEM, Lang::key("A pepper is a fruit: it grows from a flower, with seeds inside."), FRUIT_NEVER},
    {Lang::key("an apple"), FRUIT, LEAF, Lang::key("An apple is a fruit: it grows from a flower and has pips inside."), FRUIT_NEVER},
    {Lang::key("a pea plant"), SEED, ROOT, Lang::key("Peas are seeds. The pod they grow in is the fruit."), (1u << FRUIT) | (1u << LEAF)},
    {Lang::key("a kidney bean plant"), SEED, FRUIT, Lang::key("Kidney beans are seeds. Green beans are the whole young pod: a fruit.")},
    {Lang::key("a peanut plant"), SEED, ROOT, Lang::key("Peanuts are seeds that grow underground, though they are not roots.")},
};
constexpr uint8_t FOOD_COUNT = sizeof(FOODS) / sizeof(FOODS[0]);

/* Generated questions of a level, after its written rows. */
inline uint8_t generatedCount(uint8_t level) {
    switch (clampLevel(level)) {
        case 1: return PICTURE_PARTS;
        case 9: return SEED_COUNT;
        case 11: return MEMBER_COUNT;
        case 14: return FOOD_COUNT;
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

/* A question as the screen shows it. options[0] is the answer; `fact` is the
 * explanation said after any answer. `picture` is the part the drawn plant's
 * arrow points at, or -1 for no picture. `text` is in the language make()
 * was given; `options` and `fact` are English. */
struct Question {
    char text[TEXT_ROOM];
    char options[4][OPTION_MAX];
    char fact[FACT_MAX];
    int8_t picture;
};

namespace detail {
inline uint32_t stir(uint32_t& s) {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}

/* options[0] = answer, options[1] = mistaken, two more at random from the
 * names left that `allowed` accepts. */
template <typename Allowed>
inline void pickOptions(Question& q, const char* const* names, uint8_t count, uint8_t answer,
                        uint8_t mistaken, uint32_t& s, Allowed allowed) {
    snprintf(q.options[0], OPTION_MAX, "%s", names[answer]);
    snprintf(q.options[1], OPTION_MAX, "%s", names[mistaken]);
    uint8_t rest[8];
    uint8_t n = 0;
    for (uint8_t p = 0; p < count && n < 8; ++p) {
        if (p != answer && p != mistaken && allowed(p)) rest[n++] = p;
    }
    const uint8_t a = static_cast<uint8_t>(stir(s) % n);
    uint8_t b = static_cast<uint8_t>(stir(s) % (n - 1));
    if (b >= a) ++b;
    snprintf(q.options[2], OPTION_MAX, "%s", names[rest[a]]);
    snprintf(q.options[3], OPTION_MAX, "%s", names[rest[b]]);
}
}  // namespace detail

/* Question `item` of `level` (item < poolSize(level)). The question is
 * written through `tr`: the game passes Lang::tr, and makes the question
 * again (same level, item and seed) when it comes back, so a change of
 * language while it was kept does not leave the old language's bytes. */
inline void make(uint8_t level, uint16_t item, uint32_t seed, Question& q, Lang::Words tr = Lang::asIs) {
    level = clampLevel(level);
    uint32_t s = seed == 0 ? 0x2545F491u : seed;
    q.picture = -1;
    const uint8_t rows = rowCount(level);
    if (item < rows) {
        uint16_t k = item;
        for (uint16_t i = 0; i < ROW_COUNT; ++i) {
            if (ROWS[i].level != level) continue;
            if (k-- == 0) {
                snprintf(q.text, TEXT_ROOM, "%s", tr(ROWS[i].question));
                for (uint8_t o = 0; o < 4; ++o) snprintf(q.options[o], OPTION_MAX, "%s", ROWS[i].options[o]);
                snprintf(q.fact, FACT_MAX, "%s", ROWS[i].why);
                return;
            }
        }
    }
    const uint8_t count = generatedCount(level);
    if (count == 0) {
        make(level, 0, seed, q, tr);
        return;
    }
    const uint8_t g = static_cast<uint8_t>((item - rows) % count);
    switch (level) {
        case 1: {
            q.picture = static_cast<int8_t>(g);
            snprintf(q.text, TEXT_ROOM, "%s", tr(PICTURE_QUESTION));
            uint8_t slot = 0;
            snprintf(q.options[slot++], OPTION_MAX, "%s", PICTURE_NAMES[g]);
            for (uint8_t p = 0; p < PICTURE_PARTS; ++p) {
                if (p != g) snprintf(q.options[slot++], OPTION_MAX, "%s", PICTURE_NAMES[p]);
            }
            snprintf(q.fact, FACT_MAX, "%s", PICTURE_WHY[g]);
            return;
        }
        case 9: {
            const Seed& e = SEEDS[g];
            snprintf(q.text, TEXT_ROOM, tr("How do %s travel to new places?"), tr(e.name));
            detail::pickOptions(q, TRAVEL_NAMES, TRAVEL_COUNT, e.travel, e.mistaken, s, [&e](uint8_t p) {
                return !travelTooClose(e.travel, static_cast<Travel>(p)) && !(e.never & (1u << p));
            });
            snprintf(q.fact, FACT_MAX, "%s", e.why);
            return;
        }
        case 11: {
            const Member& m = MEMBERS[g];
            snprintf(q.text, TEXT_ROOM, tr("Which group is %s in?"), tr(m.name));
            /* Only four groups, so every one is offered. */
            uint8_t slot = 0;
            snprintf(q.options[slot++], OPTION_MAX, "%s", GROUP_NAMES[m.group]);
            for (uint8_t p = 0; p < GROUP_COUNT; ++p) {
                if (p != m.group) snprintf(q.options[slot++], OPTION_MAX, "%s", GROUP_NAMES[p]);
            }
            snprintf(q.fact, FACT_MAX, "%s", m.why);
            return;
        }
        default: {  // 14
            const Food& f = FOODS[g];
            snprintf(q.text, TEXT_ROOM, tr("Which part of %s do we eat?"), tr(f.name));
            detail::pickOptions(q, PART_NAMES, PART_COUNT, f.part, f.mistaken, s,
                                [&f](uint8_t p) { return !(f.never & (1u << p)); });
            snprintf(q.fact, FACT_MAX, "%s", f.why);
            return;
        }
    }
}

}  // namespace BotanyCourse
