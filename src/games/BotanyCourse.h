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

constexpr Level LEVELS[LEVEL_COUNT] = {
    {"Parts of a plant"},    {"What each part does"}, {"What plants need"},  {"Seeds and growing"},
    {"Water's journey"},     {"Making food"},         {"Using food"},        {"Flowers and pollen"},
    {"Fruits and seeds"},    {"Life cycles"},         {"Plant groups"},      {"Plants and habitats"},
    {"Food chains"},         {"Parts we eat"},        {"Plants in our lives"}, {"Amazing plants"},
};

inline uint8_t clampLevel(uint8_t level) {
    return level == 0 ? 1 : (level > LEVEL_COUNT ? LEVEL_COUNT : level);
}
inline const char* levelName(uint8_t level) { return LEVELS[clampLevel(level) - 1].name; }

constexpr uint8_t LEVEL_LINE_MAX = 30;
inline int levelLine(uint8_t level, char* out, size_t len) {
    return snprintf(out, len, "Level %u: %s", static_cast<unsigned>(clampLevel(level)),
                    levelName(level));
}

/* One written question. options[0] is the answer; `why` is said after it. */
struct Row {
    uint8_t level;
    const char* question;
    const char* options[4];
    const char* why;
};

constexpr Row ROWS[] = {
    // ---- 1. Parts of a plant: the names ----
    {1, "Which part holds a plant in the soil?", {"The roots", "The leaves", "The petals", "The flower"},
     "Roots grip the soil, so wind and rain cannot pull the plant away."},
    {1, "Which part of a plant is usually green and flat?", {"The leaf", "The root", "The seed", "The stem"},
     "Leaves are flat and wide to catch as much sunlight as they can."},
    {1, "Which part of a plant makes the seeds?", {"The flower", "The root", "The leaf", "The stem"},
     "A flower's job is to make seeds, so that new plants can grow."},
    {1, "Which part holds a plant up?", {"The stem", "The root", "The petal", "The seed"},
     "The stem holds the leaves and flowers up towards the light."},
    {1, "Which part of a plant grows under the ground?", {"The roots", "The flower", "The leaves", "The fruit"},
     "Most roots grow down into the dark soil, away from the light."},
    {1, "What is the trunk of a tree?", {"Its stem", "Its root", "Its leaf", "Its flower"},
     "A tree's trunk is its stem, grown thick and hard with wood."},
    {1, "What are the coloured parts of a flower called?", {"Petals", "Roots", "Seeds", "Stems"},
     "Petals are the bright parts of a flower, often around its middle."},
    {1, "Which part grows from a flower and holds seeds?", {"The fruit", "The root", "The stem", "The leaf"},
     "An apple is a fruit: it grew from a flower and has seeds inside."},
    {1, "What can grow into a whole new plant?", {"A seed", "A petal", "A pebble", "A thorn"},
     "A seed holds a tiny young plant, and food for it to start growing."},
    {1, "What is a flower called before it opens?", {"A bud", "A seed", "A root", "A fruit"},
     "A bud is a flower or a leaf still folded up, waiting to open."},
    {1, "What are the very thin hairs on a root called?", {"Root hairs", "Petals", "Thorns", "Buds"},
     "Root hairs are tiny and grow in their thousands near the root's tip."},
    {1, "What joins a leaf to the stem?", {"The leaf stalk", "The petal", "The root", "The bud"},
     "The leaf stalk holds the leaf out from the stem, into the light."},
    {1, "What are the lines you can see on a leaf?", {"Veins", "Roots", "Hairs", "Cracks"},
     "Veins are bundles of tiny tubes running all through the leaf."},
    {1, "What are the small green parts under a flower's petals?", {"Sepals", "Roots", "Seeds", "Pollen"},
     "Sepals are usually green and leaf-like, just under the petals."},
    {1, "What is the hard outside of a tree trunk called?", {"Bark", "Sap", "Petals", "Pollen"},
     "Bark is the tree's tough outer skin, covering the wood inside."},
    {1, "What is the tough skin around a seed called?", {"The seed coat", "The petal", "The bark", "The root"},
     "The seed coat is a jacket that keeps the tiny plant inside safe."},
    {1, "What grows out from a tree's trunk?", {"Branches", "Roots", "Seeds", "Petals"},
     "Branches are side stems: they grow out from the trunk and hold up leaves."},
    {1, "What is the juice inside a plant's stem called?", {"Sap", "Nectar", "Pollen", "Honey"},
     "Sap is the water and food flowing through a plant's tubes."},
    {1, "What is the thin stem of a tulip often called?", {"Its stalk", "Its trunk", "Its bark", "Its root"},
     "A thin, soft stem like a tulip's is often called a stalk."},
    {1, "Where on a plant would you find petals?", {"On the flower", "On the root", "On the bark", "On the seed"},
     "Petals are part of the flower, so you only find them where it blooms."},

    // ---- 2. What each part does ----
    {2, "What do roots soak up from the soil?", {"Water", "Sunlight", "Seeds", "Sugar"},
     "Roots soak up water, and minerals from the soil come in with it."},
    {2, "What do leaves catch to make food?", {"Sunlight", "Rain", "Soil", "Insects"},
     "Leaves use the energy in sunlight to make the plant's food."},
    {2, "What does the stem carry up to the leaves?", {"Water", "Soil", "Seeds", "Petals"},
     "Tiny tubes in the stem carry water from the roots up to the leaves."},
    {2, "What does the stem carry down from the leaves?", {"Food", "Soil", "Rain", "Pollen"},
     "Sugar made in the leaves travels down to the roots, fruits and seeds."},
    {2, "Why are many flowers bright and sweet-smelling?",
     {"To bring insects", "To keep warm", "To drink water", "To scare birds"},
     "Colour and scent tell bees and butterflies there is food here."},
    {2, "What sweet drink do flowers make for insects?", {"Nectar", "Sap", "Milk", "Juice"},
     "Nectar pays insects to visit; bees make it into honey at the hive."},
    {2, "What job does a fruit do?",
     {"Protects the seeds", "Makes the food", "Drinks the water", "Holds the plant up"},
     "A fruit wraps the seeds and helps them travel to a new place."},
    {2, "Where does a plant make most of its food?",
     {"In its leaves", "In its roots", "In its seeds", "In the soil"},
     "Leaves are the plant's kitchen: food is made there from light, water, air."},
    {2, "Tiny holes in a leaf let what in and out?", {"Air", "Soil", "Seeds", "Insects"},
     "The holes are called stomata. They open and close like little mouths."},
    {2, "What do a cactus's sharp spines do?",
     {"Keep animals off", "Make the seeds", "Catch sunlight", "Soak up rain"},
     "Spines stop thirsty animals biting into the cactus to get its water."},
    {2, "What do petals do for a flower?",
     {"Attract insects", "Hold it in soil", "Carry water", "Make sugar"},
     "Bright petals are a sign to insects: come and visit, there is food here."},
    {2, "What do root hairs do?", {"Soak up water", "Make seeds", "Catch light", "Attract bees"},
     "Thousands of thin hairs give a root far more surface to drink through."},
    {2, "Why are most leaves thin and flat?",
     {"To catch more light", "To hold water in", "To scare animals", "To store seeds"},
     "A thin, wide leaf lets light reach every part of it."},
    {2, "What do the veins in a leaf do?",
     {"Move water and food", "Make pollen", "Hold soil", "Make nectar"},
     "Veins bring water into the leaf and carry the food it makes away."},
    {2, "What do sepals do?", {"Protect the bud", "Make the pollen", "Soak up water", "Make the food"},
     "Before a flower opens, its sepals wrap round the bud and keep it safe."},
    {2, "What does bark do for a tree?", {"Protects it", "Makes its food", "Makes its seeds", "Drinks water"},
     "Bark keeps out insects and germs, and stops the tree drying out."},
    {2, "Why do roots spread out so far?",
     {"To find water", "To catch light", "To make seeds", "To find insects"},
     "Wide roots find more water and hold the plant firmly in the ground."},
    {2, "What does a tendril do for a climbing plant?",
     {"Grips onto things", "Makes food", "Drinks rain", "Holds seeds"},
     "Tendrils wind round sticks and wires, so peas can climb to the light."},
    {2, "What do the prickles on a rose stem do?",
     {"Keep animals off", "Make food", "Catch rain", "Attract bees"},
     "Sharp prickles stop animals eating the stems, and help a rose climb."},
    {2, "What does the waxy skin on a leaf do?",
     {"Keeps water in", "Makes pollen", "Catches insects", "Makes it heavy"},
     "A thin layer of wax on the leaf stops it from drying out."},
    {2, "Which part takes in most of a plant's water?",
     {"The roots", "The flowers", "The leaves", "The fruit"},
     "Water goes in through the roots, mostly near their growing tips."},
    {2, "Why do some plants have hairy leaves?",
     {"To keep water in", "To catch food", "To make seeds", "To grow faster"},
     "Fine hairs keep still air on the leaf, so it loses less water."},
    {2, "What does a long stem do for a flower?",
     {"Holds it up high", "Makes its pollen", "Colours it", "Plants its seeds"},
     "Held up high, flowers are easy for insects to find and wind to reach."},
    {2, "What does the tip of a root do as it grows?",
     {"Pushes through soil", "Makes flowers", "Catches light", "Makes nectar"},
     "A tough cap on the root's tip protects it as it pushes through the soil."},

    // ---- 3. What plants need, and why ----
    {3, "Which of these do plants need to make food?", {"Sunlight", "Darkness", "Snow", "Sand"},
     "Plants need light, water and air to make their food."},
    {3, "What happens to a plant with no water?",
     {"It wilts", "It grows faster", "It flowers", "It turns blue"},
     "Without water a plant goes floppy, or wilts, and can die."},
    {3, "Which gas do plants take in to make food?", {"Carbon dioxide", "Oxygen", "Helium", "Smoke"},
     "Plants take in carbon dioxide, the gas we breathe out, to make food."},
    {3, "What does soil give a plant?", {"Water and minerals", "Sunlight", "Pollen", "Nectar"},
     "Soil holds water and the minerals a plant needs to grow strong."},
    {3, "A plant kept in a dark cupboard turns what colour?",
     {"Pale yellow", "Bright green", "Deep blue", "Bright red"},
     "Without light a plant cannot make its green colouring, so it goes pale."},
    {3, "Which way does a plant on a windowsill lean?",
     {"Towards the light", "Away from light", "Down to the floor", "It never leans"},
     "Shoots bend towards the light so their leaves can catch more of it."},
    {3, "Can a plant grow without any soil?", {"Yes, in water", "No, never", "Only in sand", "Only in snow"},
     "Some plants grow with their roots in water that has minerals added."},
    {3, "Where do wild plants get their water?",
     {"From rain", "From sunlight", "From wind", "From rocks"},
     "Rain soaks into the soil, and roots drink it up from there."},
    {3, "Which of these can a plant make itself?", {"Sugar", "Light", "Water", "Air"},
     "Plants make their own sugar from light, water and air."},
    {3, "Why do gardeners add compost to soil?",
     {"To feed the plants", "To keep birds off", "To make it dry", "To make it cold"},
     "Compost is rotted plants and food scraps, full of minerals for plants."},
    {3, "Which of these does a plant use water for?",
     {"Making food", "Making noise", "Catching insects", "Making soil"},
     "Water is part of the recipe for food, and it keeps the plant's cells firm."},
    {3, "Why does a wilted plant stand up after watering?",
     {"Its cells fill up", "It grows bones", "The Sun lifts it", "The soil pushes it"},
     "Water fills the plant's cells and makes them firm, like air in a balloon."},
    {3, "What happens to most plants in soil that is always soaked?",
     {"Their roots rot", "They grow faster", "They float away", "They turn blue"},
     "Roots need air too. In soggy soil they cannot breathe, and they rot."},
    {3, "Why do roots need air in the soil?", {"To breathe", "To make sugar", "To make pollen", "To keep warm"},
     "Every living cell breathes, roots too. Air sits in the gaps in the soil."},
    {3, "Why do plants need minerals from the soil?",
     {"To grow healthy", "To taste sweet", "To catch insects", "To make light"},
     "Minerals such as nitrogen help a plant build new leaves, roots, flowers."},
    {3, "Why do plants grow slowly in winter?",
     {"It is cold and dark", "They are hungry", "There is no air", "The soil is gone"},
     "Cold slows a plant down, and short days give it less light for food."},
    {3, "Why do gardeners space seedlings apart?",
     {"So each gets light", "To look neat", "To keep them warm", "So birds see them"},
     "Crowded plants share out light, water and minerals, and all grow weak."},
    {3, "Why do weeds harm garden plants?",
     {"They take water", "They bite them", "They bring snow", "They are too loud"},
     "Weeds grow fast and take the light, water and minerals others need."},
    {3, "Besides light and water, what do most plants need?", {"Warmth", "Salt", "Ice", "Smoke"},
     "Most plants grow best when it is warm, and frost can kill tender ones."},
    {3, "How does air get into a leaf?",
     {"Through tiny holes", "Through its veins", "Through the soil", "It never does"},
     "Air goes in and out through tiny holes, mostly under the leaf."},
    {3, "What does a plant need light for?", {"To make food", "To stay warm", "To see", "To drink"},
     "Light is the energy a plant uses to make sugar in its leaves."},
    {3, "Why does a plant under a big tree grow badly?",
     {"It is in shade", "It is too wet", "It is too windy", "It is too tall"},
     "The tree's leaves catch the light first, leaving little for below."},
    {3, "Why should a plant pot have a hole in its bottom?",
     {"So water drains out", "So air gets out", "So worms get in", "So it is lighter"},
     "Spare water runs out, so the roots do not sit in water and rot."},
    {3, "Which mineral helps plants grow green leaves?", {"Nitrogen", "Gold", "Salt", "Sugar"},
     "Plants need nitrogen to build leaves; without it, leaves turn yellow."},

    // ---- 4. Seeds and growing ----
    {4, "What does a seed need to start growing?",
     {"Water and warmth", "Bright light", "Salt", "Strong wind"},
     "Most seeds wake up when they are warm and wet; many need no light yet."},
    {4, "What is it called when a seed starts to grow?",
     {"Germination", "Pollination", "Photosynthesis", "Wilting"},
     "In germination the seed splits open and a tiny root pushes out."},
    {4, "What comes out of a seed first?", {"The root", "The flower", "The fruit", "The bud"},
     "The root comes out first, to hold on and to find water."},
    {4, "What is a young plant just out of its seed called?", {"A seedling", "A bud", "A fruit", "A petal"},
     "A seedling is a young plant with its very first leaves."},
    {4, "What grows from an acorn?", {"An oak tree", "An apple tree", "A pine tree", "A sunflower"},
     "Every huge oak tree started as one small acorn."},
    {4, "Which way do roots grow, however a seed is planted?", {"Down", "Up", "Sideways", "In circles"},
     "Roots can sense gravity, so they always turn to grow downwards."},
    {4, "Which way do shoots grow from a seed?", {"Up", "Down", "Sideways", "In circles"},
     "Shoots grow up, away from gravity and towards the light."},
    {4, "How long can some seeds wait before they grow?",
     {"Many years", "One hour", "One minute", "Not a moment"},
     "Some seeds stay asleep for years, until the soil is warm and wet."},
    {4, "What is inside a seed?", {"A tiny plant", "Only water", "A small insect", "Nothing at all"},
     "Inside is a tiny plant, with a store of food to start it off."},
    {4, "What feeds a seedling before its leaves open?", {"Food in the seed", "Soil", "Rain", "Sunlight"},
     "The seed holds a packed lunch of starch or oil for the young plant."},
    {4, "What are a bean seed's two fat halves?", {"Seed leaves", "Petals", "Roots", "Buds"},
     "Seed leaves are full of stored food for the young plant."},
    {4, "Does a seed need light to sprout?", {"Many do not", "Yes, always", "Only red light", "Only moonlight"},
     "Many seeds sprout in dark soil, though some tiny ones need light."},
    {4, "Where on a plant do new cells make it longer?",
     {"At its tips", "In the middle", "Only in the root", "In the soil"},
     "New cells are made at the tips of shoots and roots, so plants grow there."},
    {4, "If you mark a tree trunk, what happens to the mark over the years?",
     {"Stays at one height", "Moves up", "Moves down", "Grows bigger leaves"},
     "Trees grow taller only at their tips, so a mark stays where it was."},
    {4, "What makes a tree trunk get thicker?",
     {"A new ring each year", "Water in the bark", "Leaves falling", "Soil climbing up"},
     "Every year a thin layer of new wood grows under the bark: a ring."},
    {4, "How can you tell a tree's age once it is cut down?",
     {"Count its rings", "Count its leaves", "Measure its roots", "Weigh it"},
     "Most trees add one ring of wood every year, so the rings count years."},
    {4, "What does a seed take in first when it starts to grow?", {"Water", "Sunlight", "Sugar", "Pollen"},
     "A seed soaks up water and swells, which splits its coat open."},
    {4, "Why should you not plant a seed too deep?",
     {"Its food runs out", "It gets too hot", "Worms eat it", "It turns to sand"},
     "A seedling lives on its seed's food until it reaches the light."},
    {4, "Which way does a shoot grow in a dark box with one hole?",
     {"Towards the hole", "Away from the hole", "Straight down", "Round in circles"},
     "Shoots bend towards light, even through a maze to a small hole."},
    {4, "Turn a sprouting bean on its side. Which way does its root turn?",
     {"Down again", "Up", "Sideways", "It stops growing"},
     "Roots sense gravity and curve until they grow downwards again."},
    {4, "What grows first from a sunflower seed?",
     {"Roots and leaves", "The flower", "The seeds", "The fruit"},
     "A plant needs roots and leaves to feed itself before it can flower."},
    {4, "Why do seeds sprout better in warm soil than cold?",
     {"Warmth wakes them", "Snow feeds them", "Worms like it", "The Sun pulls them"},
     "Warmth speeds up the living work inside a seed, so it wakes and grows."},
    {4, "Why are seeds dry when they are sold in packets?",
     {"So they stay asleep", "So they taste nice", "So they float", "So they are heavy"},
     "Dry seeds cannot start growing, so they keep until they are watered."},
    {4, "Why does a seedling turn green once it reaches light?",
     {"It makes chlorophyll", "It gets painted", "It is cold", "It eats grass"},
     "In the light it makes green chlorophyll and starts feeding itself."},

    // ---- 5. Water's journey ----
    {5, "Where does water get into a plant?",
     {"Through root hairs", "Through petals", "Through flowers", "Through bark"},
     "Water soaks in through the root hairs, near the tips of the roots."},
    {5, "What carries water up the stem?", {"Tiny tubes", "Little pumps", "Worms", "Air bubbles"},
     "A stem is full of thin tubes, like a bundle of drinking straws."},
    {5, "Where does most of a plant's water leave it?",
     {"Through its leaves", "Through its roots", "Through flowers", "Through its seeds"},
     "Water escapes as vapour through the tiny holes in the leaves."},
    {5, "What is water escaping from leaves called?",
     {"Transpiration", "Pollination", "Germination", "Photosynthesis"},
     "Transpiration is water leaving the leaves as an invisible gas."},
    {5, "What pulls water up a tall tree?",
     {"Water leaving leaves", "The bark squeezing", "The wind blowing", "Birds on top"},
     "As water leaves the leaves, it tugs the water behind it up, like a straw."},
    {5, "Put a white flower in coloured water. What happens?",
     {"It changes colour", "It turns to stone", "It melts", "Nothing ever"},
     "Coloured water travels up the stem's tubes, all the way to the petals."},
    {5, "On which day does a plant lose water fastest?",
     {"Hot, dry and windy", "Cold and still", "Wet and foggy", "Dark and damp"},
     "Heat, wind and dry air carry water out of the leaves faster."},
    {5, "Why do plants wilt on a hot day?",
     {"They lose water fast", "They are tired", "They are too cold", "They are asleep"},
     "Leaves lose water faster than the roots can drink, so the plant flops."},
    {5, "What do a leaf's tiny holes do when it is short of water?",
     {"They close", "They open wide", "They get bigger", "They make water"},
     "Closed holes save water, though they also stop air getting in."},
    {5, "Where are most of a leaf's tiny holes?",
     {"On the underside", "On the top", "On the edges", "On the stalk"},
     "Underneath, the holes are shaded from the Sun, so less water escapes."},
    {5, "How does water leaving the leaves help a plant?",
     {"It cools the plant", "It makes it heavy", "It feeds insects", "It makes it sweet"},
     "Like sweat on your skin, water leaving the leaves cools them down."},
    {5, "What travels up the stem with the water from the roots?",
     {"Minerals", "Sugar", "Pollen", "Seeds"},
     "Minerals from the soil ride up in the water to every part of the plant."},
    {5, "Where does the water that plants lose go?",
     {"Into the air", "Into the Sun", "Into space", "Down to the roots"},
     "It becomes water vapour in the air, and later it can fall as rain."},
    {5, "How do big forests help to make rain?",
     {"Trees give off water", "Trees are tall", "Trees are noisy", "Trees are green"},
     "Forest trees give out so much water vapour that it helps form clouds."},
    {5, "How much water can a big tree lose on a hot day?",
     {"Hundreds of litres", "One cupful", "One drop", "None at all"},
     "A large tree can give off hundreds of litres of water on a summer day."},
    {5, "Stand celery in coloured water, then cut it. What do you see?",
     {"Coloured dots", "Green stripes", "A seed", "Nothing at all"},
     "The coloured dots are the tubes that carried the water up the stalk."},
    {5, "What happens to a plant whose roots are cut off?",
     {"It soon wilts", "It grows more", "It flowers", "It turns blue"},
     "With no roots, nothing can take water in, and the leaves soon wilt."},
    {5, "Why do cut flowers last longer in water?",
     {"Their stems drink it", "The vase is cold", "Water is food", "Water stops bugs"},
     "The cut stem keeps drinking water, so the petals stay firm."},
    {5, "Why do roots grow towards damp soil?",
     {"To find a drink", "To find light", "To find bugs", "To keep warm"},
     "Roots grow more on the side where the soil is damp, so they find water."},
    {5, "Why do houseplants need less water in winter?",
     {"They use less", "They are frozen", "They grow faster", "They hate water"},
     "In cool, dim weather a plant grows slowly and loses less water."},
    {5, "What keeps a soft, green stem standing up?",
     {"Water inside it", "Bones", "Air bubbles", "Sand"},
     "Soft stems stay upright because their cells are full of water."},
    {5, "Tie a clear bag over a leaf in the Sun. What forms inside?",
     {"Drops of water", "Pollen", "Sugar", "Dust"},
     "Water vapour from the leaf turns back into drops on the bag."},

    // ---- 6. Making food ----
    {6, "What do plants make their food from?",
     {"Light, water and air", "Soil only", "Insects", "Rocks"},
     "Leaves join water and carbon dioxide using the energy in sunlight."},
    {6, "What is it called when plants make food from light?",
     {"Photosynthesis", "Germination", "Pollination", "Evaporation"},
     "Photosynthesis is how plants make sugar from light, water and air."},
    {6, "What does 'photo' in photosynthesis mean?", {"Light", "Water", "Leaf", "Food"},
     "'Photo' means light, and 'synthesis' means putting together."},
    {6, "What makes leaves green?", {"Chlorophyll", "Water", "Soil", "Sunlight"},
     "Chlorophyll is the green stuff in leaves that catches sunlight."},
    {6, "Which gas do plants give out that we breathe in?",
     {"Oxygen", "Carbon dioxide", "Smoke", "Helium"},
     "Plants give out oxygen as they make food, and we breathe it in."},
    {6, "What food do leaves make?", {"Sugar", "Salt", "Butter", "Bread"},
     "Leaves make sugar. The plant grows with it and stores some as starch."},
    {6, "What is the sugar a leaf makes called?", {"Glucose", "Salt", "Vinegar", "Pepper"},
     "Glucose is the sugar. The plant can turn it into starch, oils and wood."},
    {6, "When can a plant make its food?",
     {"When it is light", "Only at night", "Only in winter", "Never"},
     "Photosynthesis needs light, so it stops when the Sun goes down."},
    {6, "Why do many leaves turn red and gold in autumn?",
     {"The green fades", "They get sunburnt", "Birds paint them", "They catch a cold"},
     "Green chlorophyll breaks down so yellows show; many leaves also make new reds."},
    {6, "What do plants need from sunlight?", {"Energy", "Water", "Soil", "Seeds"},
     "Sunlight is the energy that powers a plant's food-making."},
    {6, "What are the tiny green parts in leaf cells called?",
     {"Chloroplasts", "Root hairs", "Petals", "Pollen grains"},
     "Chloroplasts are where a leaf turns light, water and air into sugar."},
    {6, "What does a plant turn spare sugar into for storing?", {"Starch", "Salt", "Pollen", "Wax"},
     "Starch is many sugars joined up, a store the plant can use later."},
    {6, "Which colour of light do leaves use least?", {"Green", "Red", "Blue", "Violet"},
     "Leaves reflect more green light than red or blue, so they look green."},
    {6, "Where does most of the stuff in a tree's wood come from?",
     {"From the air", "From the soil", "From worms", "From the Sun"},
     "Most of a tree is built from carbon dioxide it took from the air!"},
    {6, "What happens to food-making on a cloudy day?",
     {"It slows down", "It speeds up", "It stops for ever", "It turns blue"},
     "Less light means less energy, so the leaf makes food more slowly."},
    {6, "Why do plants not need to eat like animals?",
     {"They make their food", "They are not hungry", "They eat soil", "They eat rain"},
     "Plants make food from light, so they never need a meal."},
    {6, "Which part of a cactus makes its food?",
     {"Its green stem", "Its spines", "Its roots", "Its flowers"},
     "A cactus's leaves are spines, so its fat green stem makes the food."},
    {6, "Why is it good for us that plants make oxygen?",
     {"We breathe it", "It smells nice", "It is tasty", "It makes rain"},
     "Much of the oxygen we breathe was made by plants and tiny sea algae."},
    {6, "Why do leaves spread out without covering each other?",
     {"So all get light", "To look nice", "To keep dry", "To hide seeds"},
     "Leaves spread out so few sit in another's shade, catching more light."},
    {6, "Why does a pond plant give off bubbles in sunlight?",
     {"It makes oxygen", "It is boiling", "Fish breathe out", "It is wet"},
     "The bubbles are oxygen, made as the plant uses light to make food."},
    {6, "Which of these is NOT needed to make food in a leaf?",
     {"Soil", "Light", "Water", "Carbon dioxide"},
     "Leaves make food from light, water and carbon dioxide; soil gives minerals."},
    {6, "Why are leaves at the top of a plant so useful?",
     {"They get most light", "They are the oldest", "They hold water", "They make seeds"},
     "High leaves are not shaded, so they catch the most light for food."},

    // ---- 7. Using food: respiration and stores ----
    {7, "Do plants breathe?", {"Yes, all the time", "No, never", "Only at night", "Only in winter"},
     "Like us, every living plant cell uses oxygen to get energy from food."},
    {7, "What do plants use oxygen for?",
     {"Getting energy", "Making colour", "Making pollen", "Floating"},
     "Plants break down sugar with oxygen to get energy, just as we do."},
    {7, "What gas does a plant give out at night?", {"Carbon dioxide", "Oxygen", "Helium", "Steam"},
     "In the dark no food is made, so it gives out carbon dioxide, not oxygen."},
    {7, "What is it called when living things use food for energy?",
     {"Respiration", "Pollination", "Germination", "Evaporation"},
     "Respiration happens in every living cell, day and night."},
    {7, "Photosynthesis makes food. What does respiration do?",
     {"Uses the food", "Makes more food", "Makes pollen", "Drinks water"},
     "Respiration lets out the energy stored in sugar, so the plant can live."},
    {7, "In daylight, which gas does a leaf give out most?",
     {"Oxygen", "Carbon dioxide", "Smoke", "Helium"},
     "By day food-making makes more oxygen than the plant uses, so it goes out."},
    {7, "What does a plant use its energy for?", {"Growing", "Sleeping", "Shouting", "Walking"},
     "Energy from food builds new cells, roots, leaves, flowers and seeds."},
    {7, "Where does a potato plant store its food?",
     {"In its potatoes", "In its flowers", "In its leaves", "In the air"},
     "Potatoes are underground stores of food for growing again next year."},
    {7, "What food is stored in a potato?", {"Starch", "Salt", "Butter", "Honey"},
     "Most of a potato is starch: sugar packed away for the plant."},
    {7, "What food do nuts and sunflower seeds store?", {"Oil", "Salt", "Sand", "Smoke"},
     "Many seeds pack in oil, which holds lots of energy in a small space."},
    {7, "Why can tulips grow so fast in spring?",
     {"Food in their bulb", "Warm snow", "Bees push them", "They eat insects"},
     "A bulb stores last year's food, so the shoot can grow up quickly."},
    {7, "Why do roots need food sent from the leaves?",
     {"They cannot make it", "To make them sweet", "To feed worms", "To make pollen"},
     "Roots are in the dark, so food made in the leaves is sent down to them."},
    {7, "Why does a carrot store food in its root?",
     {"To flower next year", "To feed rabbits", "To keep warm", "To be heavy"},
     "A carrot grows leaves one year and uses its store to flower the next."},
    {7, "What happens to the food stored in a sprouting seed?",
     {"It is used up", "It grows bigger", "It turns to soil", "It turns to pollen"},
     "The young plant uses it for energy until its leaves can make more."},
    {7, "Where does a maple tree keep food over winter?",
     {"In its wood", "In its leaves", "In its flowers", "In the snow"},
     "Starch stored in the wood turns into sugary sap in early spring."},
    {7, "Which living things use respiration?",
     {"All of them", "Only animals", "Only plants", "Only people"},
     "Plants, animals and tiny living things all get energy by respiration."},
    {7, "Where does sugar cane store its sugar?",
     {"In its stems", "In its flowers", "In its roots", "In its seeds"},
     "Sugar cane stores sugar in its tall stems, and we squeeze it out."},
    {7, "Why are seeds such good food for animals?",
     {"They store food", "They are colourful", "They are soft", "They grow fast"},
     "A seed is packed with food for its young plant, so it feeds animals too."},
    {7, "What happens to a plant left in the dark for weeks?",
     {"It uses up its food", "It grows stronger", "It turns red", "It flowers"},
     "With no light it cannot make food, so it uses its stores and weakens."},
    {7, "Why does fruit taste sweet when it is ripe?",
     {"Starch became sugar", "Bees made it sweet", "Rain fell on it", "Salt was added"},
     "As fruit ripens, its starch turns to sugar, which tempts animals."},
    {7, "Does a plant breathe in the daytime too?",
     {"Yes, day and night", "No, only at night", "No, never", "Only on Sundays"},
     "Respiration never stops; by day food-making simply hides it."},
    {7, "Why does an old, sprouting potato go soft and wrinkly?",
     {"Its food is used up", "It is too cold", "It drank too much", "It is sunburnt"},
     "The new shoots live on the potato's stored food, so it shrinks."},

    // ---- 8. Flowers and pollen ----
    {8, "What is the yellow dust in a flower called?", {"Pollen", "Nectar", "Sap", "Sand"},
     "Pollen has to reach a stigma, often on another flower, before seeds grow."},
    {8, "Which of these carries pollen from flower to flower?",
     {"A bee", "A snail", "A worm", "A spider"},
     "A bee picks up pollen as it visits flower after flower."},
    {8, "What is moving pollen between flowers called?",
     {"Pollination", "Germination", "Photosynthesis", "Watering"},
     "Pollination is what lets a flower make seeds."},
    {8, "Which plant's pollen is carried by the wind?", {"Grass", "Sunflower", "Rose", "Daisy"},
     "Grasses have small, plain flowers: they need the wind, not insects."},
    {8, "What do bees collect from flowers?",
     {"Nectar and pollen", "Water and soil", "Leaves and twigs", "Seeds and fruit"},
     "Bees drink nectar for energy and carry pollen home to feed their young."},
    {8, "Which part of a flower makes pollen?", {"The stamens", "The petals", "The sepals", "The stem"},
     "Stamens are thin stalks, each topped with a pollen-making bag."},
    {8, "Which sticky part of a flower catches pollen?",
     {"The stigma", "The stamen", "The petal", "The sepal"},
     "Pollen sticks to the stigma, at the top of the flower's middle part."},
    {8, "Where in a flower do the seeds form?",
     {"In the ovary", "In the petals", "In the stamens", "In the stem"},
     "The ovary at the flower's base holds ovules that become seeds."},
    {8, "What does pollen do once it lands on a stigma?",
     {"Grows a tube down", "Turns into a seed", "Flies away", "Becomes nectar"},
     "It grows a tiny tube down to an ovule, so the two can join."},
    {8, "What is it called when pollen joins with an ovule?",
     {"Fertilisation", "Germination", "Evaporation", "Respiration"},
     "After fertilisation, the ovule grows into a seed."},
    {8, "What happens to the petals after pollination?",
     {"They fall off", "They grow bigger", "They turn to seeds", "They make nectar"},
     "The petals' job is done, so they wither and drop."},
    {8, "Why are flowers that use the wind often plain?",
     {"No need for insects", "They are shy", "They are young", "They are sick"},
     "Wind does not look at colours, so grasses need no bright petals."},
    {8, "Why do plants that use the wind make so much pollen?",
     {"Most is lost", "To feed bees", "To look pretty", "To make it rain"},
     "The wind scatters pollen everywhere; only a little reaches a flower."},
    {8, "Which pollen gives people hay fever most?",
     {"Wind-blown pollen", "Pollen in honey", "Heavy pollen", "No pollen at all"},
     "Light, wind-blown pollen from grasses and trees floats into our noses."},
    {8, "Which animal visits flowers at night?", {"Moths", "Snails", "Worms", "Fish"},
     "Night flowers are often pale and sweet-smelling, so moths find them."},
    {8, "Which bird drinks nectar and carries pollen?", {"Hummingbird", "Penguin", "Owl", "Ostrich"},
     "Hummingbirds hover at flowers and get pollen on their heads as they drink."},
    {8, "Which kind of light can bees see that we cannot?", {"Ultraviolet", "Black", "Grey", "Brown"},
     "Many flowers have ultraviolet lines that guide bees to the nectar."},
    {8, "Why is it best when pollen reaches a different plant?",
     {"Stronger seedlings", "Bigger petals", "More nectar", "Fewer seeds"},
     "Seeds from two parents get a mix of both, which often makes them stronger."},
    {8, "What would happen to many fruits without bees?",
     {"Far fewer fruits", "More fruits", "Bigger fruits", "No change"},
     "Apples, strawberries and many crops need insects to pollinate them."},
    {8, "Why do some flowers smell of rotten meat?",
     {"To attract flies", "To scare bees", "To keep warm", "To drink water"},
     "Flies love rotting smells, so these flowers get flies to carry pollen."},
    {8, "What happens if a flower is never pollinated?",
     {"It makes no seeds", "It grows taller", "It turns blue", "It makes more seeds"},
     "Without pollen reaching its stigma, a flower cannot make seeds."},
    {8, "Why is a bee's body so hairy?",
     {"Pollen sticks to it", "To keep it wet", "To look scary", "To help it swim"},
     "Its fuzzy hairs pick up pollen at one flower and drop it at the next."},
    {8, "What is a sunflower's big head really?",
     {"Hundreds of flowers", "One big flower", "A big seed", "A leaf"},
     "Each tiny floret in its middle is a flower that can make one seed."},
    {8, "What does a butterfly use to drink nectar?",
     {"A long tongue", "Its wings", "Its feet", "Its eyes"},
     "A butterfly's tongue uncoils like a long straw to reach deep nectar."},

    // ---- 9. Fruits and seeds ----
    {9, "Why do some seed pods burst open?",
     {"To fling seeds away", "To scare birds", "To drink water", "To make a noise"},
     "A bursting pod throws its seeds away from the parent plant."},
    {9, "Why is it good for seeds to travel far?",
     {"Room to grow", "To keep warm", "To meet insects", "To find salt"},
     "Far from its parent, a seedling gets its own light and water."},
    {9, "What does a flower's ovary become?", {"A fruit", "A root", "A leaf", "A petal"},
     "After pollination the ovary swells and ripens into a fruit round the seeds."},
    {9, "Which of these is a fruit to a scientist?",
     {"A pea pod", "A carrot", "A celery stick", "A lettuce leaf"},
     "A pea pod grew from a flower and holds seeds, so it is a fruit."},
    {9, "Why are many ripe fruits bright and sweet?",
     {"So animals eat them", "To scare birds", "To keep warm", "To grow bigger"},
     "Animals eat the fruit and carry the seeds away to drop somewhere new."},
    {9, "Why are unripe fruits green and sour?",
     {"Seeds are not ready", "They are sad", "They are old", "They are cold"},
     "Sour, green fruit says 'not yet', so animals wait until seeds are ready."},
    {9, "Which fruit has its seeds on the outside?", {"Strawberry", "Apple", "Orange", "Cherry"},
     "Each little pip on a strawberry is really a tiny fruit with a seed."},
    {9, "How many seeds does a cherry have?", {"One", "Hundreds", "None", "Ten"},
     "A cherry has one seed, inside its hard stone."},
    {9, "Why do some plants make thousands of seeds?",
     {"Most never grow", "To feed the soil", "To look pretty", "To make it rain"},
     "Most seeds are eaten or land in bad places, so lots are needed."},
    {9, "What is the fruit of an oak tree?", {"An acorn", "A cone", "A berry", "A pod"},
     "An acorn is the oak's fruit, with one big seed inside its shell."},
    {9, "What is a hazelnut?", {"A fruit with a shell", "A root", "A flower bud", "A leaf"},
     "A nut is a fruit with a hard, woody shell around one seed."},
    {9, "Why do seeds that fall under their parent grow badly?",
     {"It is too shady", "It is too hot", "They are too big", "Birds sit on them"},
     "The parent's leaves take the light and its roots take the water."},

    // ---- 10. Life cycles ----
    {10, "Which is the right order?",
     {"Seed, sprout, flower", "Flower, seed, sprout", "Sprout, seed, flower", "Seed, flower, sprout"},
     "A seed sprouts, grows into a plant, flowers, and makes new seeds."},
    {10, "What comes after a flower in a plant's life?",
     {"Fruit and seeds", "Roots", "The first leaf", "Germination"},
     "Once a flower has been pollinated, it makes fruit with seeds inside."},
    {10, "What is a plant that lives for just one year called?",
     {"An annual", "A perennial", "A biennial", "An evergreen"},
     "Annuals like sunflowers grow, flower, seed and die in one year."},
    {10, "What is a plant that lives for many years called?",
     {"A perennial", "An annual", "A biennial", "A seedling"},
     "Trees and many garden plants are perennials, living year after year."},
    {10, "What is a plant that lives for two years called?",
     {"A biennial", "An annual", "A perennial", "A seedling"},
     "Biennials like carrots grow leaves in year one and flower in year two."},
    {10, "An annual plant dies in winter. What carries on?",
     {"Its seeds", "Its petals", "Its leaves", "Its stem"},
     "Seeds rest through the cold and grow into new plants in spring."},
    {10, "How do tulips and daffodils last through winter?",
     {"As bulbs underground", "As seeds on the wind", "As open flowers", "As green leaves"},
     "A bulb is a short stem wrapped in fleshy leaves full of food."},
    {10, "Which of these can grow a new plant with no seed?",
     {"A potato", "A petal", "A pebble", "A dead leaf"},
     "Plant a potato and its eyes grow shoots: a new plant, with no seed."},
    {10, "What does a strawberry plant's runner do?",
     {"Grows a new plant", "Catches flies", "Makes nectar", "Holds fruit up"},
     "Runners creep along the ground and root where they touch soil."},
    {10, "Put a cut shoot in water. What can happen?",
     {"It grows roots", "It turns to seed", "It flowers at once", "It turns to wood"},
     "Many shoots grow roots in water: a new plant, just like the old one."},
    {10, "How do ferns make new plants?", {"With spores", "With seeds", "With flowers", "With fruit"},
     "Spores are tiny specks, finer than dust, made under a fern's fronds."},
    {10, "Where does a fern keep its spores?",
     {"Under its fronds", "In its flowers", "In its fruit", "In its roots"},
     "Turn a fern frond over and you may see brown dots full of spores."},
    {10, "Why do many trees drop their leaves in autumn?",
     {"To save water", "To feed birds", "To make room", "To keep warm"},
     "Frozen soil gives roots no water, and bare trees lose very little."},
    {10, "What happens to a bare tree in spring?",
     {"New leaves open", "It drops leaves", "It makes snow", "It falls asleep"},
     "Buds made last summer open into new leaves when it warms up."},
    {10, "How do many plants know when to flower?",
     {"By the day length", "By counting rain", "By the Moon", "By bee songs"},
     "Many plants sense how long the days are, and flower in the right season."},
    {10, "Why do some seeds need cold before they sprout?",
     {"To wait for spring", "To stay fresh", "To kill bugs", "To make them sweet"},
     "A cold spell tells the seed winter has passed, so it sprouts in spring."},
    {10, "Why do gardeners collect seeds in autumn?",
     {"To sow next year", "To paint them", "To feed snails", "To make them grow"},
     "Dry seeds can be kept all winter and sown again in spring."},
    {10, "Is a tree with no leaves in winter still alive?",
     {"Yes, it is resting", "No, it is dead", "Only its leaves", "Only at night"},
     "Bare trees are resting, with buds ready to open in spring."},
    {10, "After a bean flower is pollinated, what grows?",
     {"A pod of beans", "A root", "A new leaf", "A bulb"},
     "The flower's ovary becomes a pod, with new bean seeds inside."},
    {10, "When does a plant's life cycle start again?",
     {"When its seeds grow", "When it wilts", "When it rains", "When it is cut"},
     "New seeds sprout, and seed, plant, flower, seed goes round again."},
    {10, "What does a daffodil bulb grow each spring?",
     {"Leaves and a flower", "A potato", "A tree", "A pine cone"},
     "Food stored in the bulb pushes up leaves and a flower early in spring."},
    {10, "What does a moss grow to spread its spores?",
     {"Little capsules", "Flowers", "Cones", "Fruits"},
     "Tiny capsules on thin stalks let the spores out into the air."},

    // ---- 11. Plant groups ----
    {11, "Which plant has a tall, woody trunk?", {"A tree", "A grass", "A moss", "A fern"},
     "Trees are the tallest plants, held up by one thick woody trunk."},
    {11, "What is a low, woody plant with many stems called?", {"A shrub", "A tree", "A moss", "A cactus"},
     "Shrubs are woody like trees, but low, with many stems from the ground."},
    {11, "Which plant makes no flowers or seeds?", {"A fern", "A rose", "An apple tree", "A sunflower"},
     "Ferns spread by spores: tiny specks under their fronds."},
    {11, "Which soft, low plant grows like a green carpet?", {"Moss", "Cactus", "Oak", "Bamboo"},
     "Mosses have no real roots and soak up water like a sponge."},
    {11, "Which of these is a kind of grass?", {"Bamboo", "Oak", "Fern", "Cactus"},
     "Bamboo is a giant grass, and some kinds grow very fast."},
    {11, "Which trees keep their leaves all winter?",
     {"Evergreen trees", "Birch trees", "Maple trees", "Apple trees"},
     "Pines and firs are evergreen: their needle leaves stay all year."},
    {11, "What are trees that drop their leaves in autumn called?",
     {"Deciduous", "Evergreen", "Cactus", "Mossy"},
     "Oaks and maples are deciduous: they rest without leaves in winter."},
    {11, "What kind of plants are wheat, rice and corn?", {"Grasses", "Trees", "Ferns", "Mosses"},
     "The grains in bread, rice and popcorn all come from grasses."},
    {11, "What do conifers grow their seeds in?", {"Cones", "Flowers", "Pods", "Bulbs"},
     "Pines and firs have no flowers: seeds grow between the scales of cones."},
    {11, "Which is the biggest group of plants?",
     {"Flowering plants", "Mosses", "Ferns", "Conifers"},
     "Most kinds of plant alive today grow flowers, from grasses to oaks."},
    {11, "Is a mushroom a plant?",
     {"No, it is a fungus", "Yes, a flower", "Yes, a fern", "Yes, a moss"},
     "Mushrooms cannot make food from light. Fungi are a group of their own."},
    {11, "Why do mosses grow in damp places?",
     {"They need water", "They hate light", "They like cold", "They eat mud"},
     "With no real roots or water tubes, mosses soak water in through leaves."},
    {11, "Which group has water tubes but makes no seeds?",
     {"Ferns", "Mosses", "Conifers", "Grasses"},
     "Ferns have roots, stems and water tubes, but they make spores."},
    {11, "What makes a pine tree different from an oak?",
     {"Seeds grow in cones", "It is taller", "It has roots", "It is green"},
     "Conifers make seeds in cones; oaks make them in flowers, as acorns."},
    {11, "Which kind of plant came first on land?", {"Moss-like plants", "Roses", "Apple trees", "Sunflowers"},
     "Moss-like plants were among the first on land, long before flowers."},
    {11, "What are a pine tree's leaves called?", {"Needles", "Petals", "Spines", "Fronds"},
     "Thin, waxy needles lose little water, so pines keep them all winter."},
    {11, "What is a fern's leaf called?", {"A frond", "A needle", "A petal", "A cone"},
     "A fern frond uncurls from a tight coil called a fiddlehead."},
    {11, "Which of these is a climbing plant?", {"Ivy", "Oak", "Cactus", "Moss"},
     "Ivy climbs walls and trees with tiny roots that cling on."},

    // ---- 12. Plants and habitats ----
    {12, "Which plant stores water in a thick stem?", {"A cactus", "A fern", "A moss", "A grass"},
     "A cactus's thick stem stores water to last through dry times."},
    {12, "Where do most wild cacti grow?", {"In dry places", "In the sea", "On icebergs", "In caves"},
     "Wild cacti grow in the Americas, mostly in hot, dry places."},
    {12, "Which plant has leaves that float on a pond?",
     {"A water lily", "A cactus", "An oak tree", "A pine tree"},
     "A water lily's big round leaves float on top of the water."},
    {12, "Why are a cactus's leaves thin spines?",
     {"To lose less water", "To catch insects", "To make seeds", "To soak up rain"},
     "Thin spines lose far less water than wide leaves would."},
    {12, "Why do cacti have wide, shallow roots?",
     {"To catch rain fast", "To reach lava", "To hold rocks", "To find worms"},
     "Desert rain is rare, so wide roots soak it up before it dries away."},
    {12, "Why do water lily leaves float?",
     {"Air spaces inside", "They are frozen", "Fish hold them up", "They are plastic"},
     "Air pockets inside the leaf and stalk keep it floating in the sun."},
    {12, "Where are a water lily leaf's tiny holes?",
     {"On top of the leaf", "Underneath it", "On its roots", "Nowhere"},
     "Its underside is in the water, so its holes are on top, in the air."},
    {12, "Why do pine trees grow in a cone shape?",
     {"Snow slides off", "To look neat", "To catch birds", "To hide cones"},
     "Sloping branches let heavy snow slide off before it can snap them."},
    {12, "Why do many rainforest leaves end in a long point?",
     {"Rain runs off", "To stab insects", "To catch light", "To look nice"},
     "These drip tips let heavy rain run off quickly, so the leaf dries."},
    {12, "Why do vines climb up rainforest trees?",
     {"To reach the light", "To hide", "To eat the tree", "To keep cool"},
     "The forest floor is dark, so climbers scramble up towards the light."},
    {12, "Why are mountain plants often small and low?",
     {"Out of the wind", "They are young", "They are lazy", "There is no room"},
     "Hugging the ground keeps them out of the cold, strong winds."},
    {12, "Why do Arctic plants flower so quickly?",
     {"Summer is short", "Snow feeds them", "Bears help them", "It is dark"},
     "The Arctic summer is short but light all day, so plants rush to flower."},
    {12, "Why do sundews catch insects?",
     {"Their soil is poor", "They hate insects", "To clean the air", "For fun"},
     "Bog soil has few minerals, so sundews take them from the insects."},
    {12, "How does a mangrove tree live in salty water?",
     {"It gets rid of salt", "It drinks no water", "It eats fish", "It floats away"},
     "Mangroves filter salt out at their roots, and some push it out of leaves."},
    {12, "Why do some desert plants open their leaf holes at night?",
     {"To save water", "To see the stars", "To sleep", "To scare bats"},
     "Nights are cool, so less water escapes when the holes open then."},
    {12, "Why do desert flowers appear right after rain?",
     {"Seeds were waiting", "Rain is food", "Bees bring them", "The Sun is out"},
     "Desert seeds can wait for years, then grow and flower fast after a storm."},
    {12, "Why do some plants have thick, fleshy leaves?",
     {"To store water", "To taste nice", "To catch light", "To scare cows"},
     "Plants like aloe store water in fat leaves for dry times."},
    {12, "Why do trees on a windy coast lean one way?",
     {"The wind shapes them", "They are tired", "They are old", "Their roots slip"},
     "Strong winds from one side bend and shape the trees as they grow."},
    {12, "Which habitat has the most kinds of plants?",
     {"Tropical rainforest", "Desert", "Arctic tundra", "Mountain top"},
     "Warm, wet rainforests hold more kinds of plant than anywhere else."},
    {12, "Why do bluebells flower in early spring?",
     {"Before the shade", "Bees sleep late", "Snow helps them", "They like rain"},
     "They flower before the trees' new leaves shade the forest floor."},
    {12, "Why do some trees in dry forests have thick bark?",
     {"To survive fires", "To store sugar", "To feed birds", "To keep wet"},
     "Thick bark, like a cork oak's, shields the living wood from fire."},
    {12, "How do pond plants get air to their roots?",
     {"Air tubes in stems", "From the fish", "They need none", "From the mud"},
     "Many water plants have spongy stems with air channels down to roots."},
    {12, "What is a plant's habitat?",
     {"Where it lives", "What it eats", "How old it is", "How tall it is"},
     "A habitat gives a plant the light, water and soil it is suited to."},
    {12, "Why does a cactus die in a soggy pot?",
     {"Its roots rot", "It drowns its spines", "It gets too cold", "It grows too fast"},
     "Cacti are made for dry soil; too much water makes their roots rot."},

    // ---- 13. Food chains ----
    {13, "Who eats food that plants made?",
     {"Almost every animal", "Only cows", "Nobody at all", "Only insects"},
     "Even a lion eats animals that ate plants, so its food began in leaves."},
    {13, "What is a plant called in a food chain?",
     {"A producer", "A consumer", "A predator", "A decomposer"},
     "Plants produce food from light, so food chains on land start with them."},
    {13, "What is an animal that eats only plants called?",
     {"A herbivore", "A carnivore", "A producer", "A decomposer"},
     "Rabbits, cows and caterpillars are herbivores: they eat only plants."},
    {13, "Which of these is a herbivore?", {"A rabbit", "A fox", "An owl", "A shark"},
     "A rabbit eats grass and leaves, and may then become food for a fox."},
    {13, "Where does the energy in a food chain first come from?",
     {"The Sun", "The soil", "The rain", "The Moon"},
     "Plants catch the Sun's energy, and it passes on to each animal that eats."},
    {13, "In the chain grass, rabbit, fox, what eats the grass?",
     {"The rabbit", "The fox", "Nothing", "The Sun"},
     "The rabbit eats the grass, and the fox eats the rabbit."},
    {13, "What breaks down dead leaves into soil?",
     {"Worms and fungi", "Rain alone", "Birds", "Sunlight"},
     "Worms, fungi and tiny bacteria rot dead plants back into the soil."},
    {13, "What are living things that rot dead things called?",
     {"Decomposers", "Producers", "Herbivores", "Pollinators"},
     "Decomposers recycle dead plants, so new plants can use their minerals."},
    {13, "What would happen to animals if all plants vanished?",
     {"They would starve", "They would grow", "Nothing at all", "They would fly"},
     "With nothing to make food from sunlight, every food chain would break."},
    {13, "Which animal eats mostly bamboo?", {"Giant panda", "Lion", "Polar bear", "Shark"},
     "Giant pandas spend about half of every day eating bamboo."},
    {13, "What eats the leaves in a garden?", {"Caterpillars", "Spiders", "Ladybirds", "Frogs"},
     "Caterpillars munch leaves, and then birds eat the caterpillars."},
    {13, "What do aphids feed on?", {"Plant sap", "Other insects", "Soil", "Rain"},
     "Aphids suck sugary sap from stems, and ladybirds eat the aphids."},
    {13, "How do some plants stop animals eating them?",
     {"Spines and poisons", "Running away", "Hiding at night", "Shouting"},
     "Plants cannot run, so many have prickles, stings or bad tastes."},
    {13, "Why do nettles sting?", {"To stop animals", "To catch flies", "To drink", "To warm up"},
     "Tiny hollow hairs inject a stinging liquid into anything that brushes them."},
    {13, "How do animals help plants?",
     {"Spread their seeds", "Give them light", "Make their food", "Water them daily"},
     "Animals carry pollen and seeds, and their droppings add minerals to soil."},
    {13, "What do plants give to nearly every animal on Earth?",
     {"Food and oxygen", "Salt", "Light", "Warmth"},
     "Food and oxygen: the two things nearly every animal needs to live."},
    {13, "What is a food web?",
     {"Many food chains", "One single animal", "A spider's web", "A shopping list"},
     "Most animals eat more than one thing, so food chains join into a web."},
    {13, "What starts most food chains in the sea?", {"Tiny algae", "Sharks", "Whales", "Rocks"},
     "Tiny floating algae use sunlight like plants, and feed sea animals."},
    {13, "Milk comes from cows. Where did its energy start?",
     {"Sunlight on grass", "Clouds", "Rocks", "Cheese"},
     "Cows eat grass, so the milk's energy began as sunlight on grass."},
    {13, "A field mouse eats seeds. What might eat the mouse?",
     {"An owl", "A rabbit", "A sheep", "A butterfly"},
     "Owls hunt mice, so even an owl's food began as seeds."},
    {13, "What happens to fallen leaves in a forest?",
     {"They rot into soil", "They turn to rock", "They fly away", "They grow again"},
     "Rotting leaves feed the soil, and the trees take those minerals back."},
    {13, "Why are bees important for our food?",
     {"They pollinate crops", "They make bread", "They water crops", "They scare pests"},
     "Many fruits and nuts we eat need bees to pollinate their flowers."},

    // ---- 14. Parts we eat (written; the foods table adds the rest) ----
    {14, "Which part of the rice plant do we eat?", {"The seeds", "The roots", "The leaves", "The flowers"},
     "Each grain of rice is the seed of a rice grass plant."},
    {14, "What is a popcorn kernel?", {"A seed", "A root", "A flower", "A leaf"},
     "Heated, the water in each corn seed turns to steam and bursts it open."},
    {14, "Which spice is the bark of a tree?", {"Cinnamon", "Cloves", "Pepper", "Salt"},
     "Cinnamon is the dried inner bark of the cinnamon tree, rolled into sticks."},
    {14, "Which spice is a dried flower bud?", {"Cloves", "Cinnamon", "Ginger", "Salt"},
     "Cloves are flower buds picked before they open, then dried."},

    // ---- 15. Plants in our lives ----
    {15, "What is cotton for clothes made from?", {"A plant", "A sheep", "A rock", "Oil"},
     "Cotton is the fluffy fibre around the seeds of the cotton plant."},
    {15, "What do we make from the sap of maple trees?", {"Maple syrup", "Honey", "Jam", "Butter"},
     "It takes about 40 litres of sap to make one litre of maple syrup."},
    {15, "Which of these do we get from plants?", {"Wood and paper", "Steel", "Glass", "Salt"},
     "Wood, paper, cotton and many medicines all come from plants."},
    {15, "What is paper made from?", {"Wood", "Plastic", "Stone", "Wool"},
     "Paper is made from wood: tree fibres mashed with water and pressed flat."},
    {15, "Where does natural rubber come from?", {"Tree sap", "Oil wells", "Rocks", "Animals"},
     "Rubber trees ooze a milky sap called latex, which is made into rubber."},
    {15, "Which plant gives us linen cloth?", {"Flax", "Oak", "Cactus", "Moss"},
     "Linen is woven from fibres in the stems of the flax plant."},
    {15, "What is cork made from?", {"Tree bark", "Rocks", "Plastic", "Leaves"},
     "Cork is the bark of the cork oak, taken without cutting the tree down."},
    {15, "Where were many medicines first found?", {"In plants", "In rocks", "In clouds", "In sand"},
     "Many medicines were first found in plants, and more are still found."},
    {15, "Why do people plant trees in cities?",
     {"Shade and clean air", "To make it noisy", "To make it hotter", "To scare birds"},
     "Trees cool streets with shade and water vapour, and catch dust."},
    {15, "What do tree roots do on a hillside?",
     {"Hold the soil", "Make it slippery", "Push it down", "Eat the rocks"},
     "Roots bind the soil, so heavy rain does not wash the hillside away."},
    {15, "What is growing crops for food called?", {"Farming", "Fishing", "Mining", "Hunting"},
     "Farming began about 10,000 years ago, when people first sowed seeds."},
    {15, "Which plant gives us most of the world's sugar?",
     {"Sugar cane", "Oak", "Rice", "Moss"},
     "Most sugar comes from sugar cane stems; most of the rest from beet roots."},
    {15, "Which part of the tea bush makes tea?", {"Its leaves", "Its roots", "Its bark", "Its seeds"},
     "Black and green tea are the dried leaves of the tea bush."},
    {15, "What is coffee made from?", {"Roasted seeds", "Dried leaves", "Roots", "Bark"},
     "Coffee 'beans' are the roasted seeds of the coffee plant's berries."},
    {15, "Why is it best to leave wild flowers unpicked?",
     {"They need to seed", "They are heavy", "They will bite", "They run away"},
     "Left alone, wild flowers make seeds and feed insects; picked, they cannot."},
    {15, "What can you do to help bees?",
     {"Grow flowers", "Pick all flowers", "Spray the weeds", "Cut all the grass"},
     "Flowers full of nectar and pollen give bees the food they need."},
    {15, "What is compost made from?",
     {"Rotted plant scraps", "Sand and salt", "Plastic bags", "Old metal"},
     "Peels, leaves and grass clippings rot down into rich food for soil."},
    {15, "Why is cutting down rainforests a problem?",
     {"Animals lose homes", "It makes more rain", "Trees grow back fast", "It cools the Earth"},
     "Rainforests are home to many plants and animals found nowhere else."},
    {15, "Which gas that warms the Earth do trees soak up?",
     {"Carbon dioxide", "Oxygen", "Helium", "Nitrogen"},
     "Trees lock the carbon away in their wood for many years."},
    {15, "Why do greenhouses help plants grow?",
     {"They stay warm", "They are dark", "They are windy", "They are noisy"},
     "Glass lets sunlight in and keeps the warmth, so plants grow earlier."},
    {15, "What is a wooden table made from?", {"A tree's trunk", "A tree's leaves", "A tree's roots", "Its seeds"},
     "Wood is the hard inside of a trunk, made of the stem's old water tubes."},
    {15, "What is chocolate made from?", {"Cacao seeds", "Coffee beans", "Peas", "Rice"},
     "Chocolate is made from the seeds of the cacao tree, roasted and ground."},

    // ---- 16. Amazing plants ----
    {16, "What is the tallest kind of tree?", {"Coast redwood", "Oak", "Palm", "Apple"},
     "Coast redwoods in California can grow over 100 metres tall."},
    {16, "Which plant catches and eats insects?", {"Venus flytrap", "Sunflower", "Daisy", "Grass"},
     "Its leaves snap shut when an insect touches tiny hairs inside."},
    {16, "Which plant has the biggest single flower?", {"Rafflesia", "Sunflower", "Rose", "Tulip"},
     "A rafflesia flower can be a metre wide, and smells of rotten meat."},
    {16, "Which plant folds its leaves when you touch them?",
     {"Sensitive plant", "Cactus", "Fern", "Moss"},
     "Touch a sensitive plant and its little leaves fold shut in seconds."},
    {16, "How old can some trees live to be?",
     {"Thousands of years", "About ten years", "About a year", "About a week"},
     "Some bristlecone pines are more than 4,000 years old."},
    {16, "Which plant grows fastest of all?", {"Bamboo", "Oak", "Cactus", "Moss"},
     "Some bamboo can grow almost a metre in a single day."},
    {16, "Which plant has the biggest seed?", {"Coco de mer", "Coconut", "Avocado", "Mango"},
     "A coco de mer seed can weigh about 17 kilograms, more than any other."},
    {16, "Which plant has floating leaves three metres wide?",
     {"Giant water lily", "Duckweed", "Clover", "Moss"},
     "The giant water lily's round leaves are strong enough to hold up a cat."},
    {16, "Which flowering plant is smaller than a grain of rice?",
     {"Watermeal", "Daisy", "Clover", "Buttercup"},
     "Watermeal floats on ponds, the smallest flowering plant on Earth."},
    {16, "Which giant flower, taller than a person, smells of rotting meat?",
     {"Titan arum", "Tulip", "Daisy", "Lily"},
     "The titan arum's flower spike can grow about three metres tall."},
    {16, "Which is the biggest single tree on Earth?",
     {"Giant sequoia", "Oak", "Palm", "Willow"},
     "A giant sequoia called General Sherman is the biggest tree by volume."},
    {16, "Which tree stores water in a huge fat trunk?", {"Baobab", "Pine", "Birch", "Willow"},
     "A baobab can store thousands of litres of water for the dry season."},
    {16, "Which plant gave the idea for hook-and-loop fasteners?",
     {"Burdock", "Rose", "Tulip", "Daisy"},
     "An inventor saw burdock burrs stuck to a dog's fur and copied the hooks."},
    {16, "Which plant traps insects in a slippery jug?",
     {"Pitcher plant", "Sunflower", "Cactus", "Fern"},
     "Insects slide into the pitcher's pool of juices and cannot climb out."},
    {16, "Which plant can live with no soil, clinging to a branch?",
     {"Air plant", "Oak", "Carrot", "Potato"},
     "Air plants take water and minerals from rain and the air."},
    {16, "Which tree's cones need a fire to let their seeds out?",
     {"Some pines", "Apple trees", "Oaks", "Palms"},
     "Fire melts the resin sealing the cones, and seeds fall on fresh ash."},
    {16, "Which seed has sprouted after more than 1,000 years?",
     {"Lotus", "Apple", "Pea", "Bean"},
     "Lotus seeds over a thousand years old have been grown into plants."},
    {16, "Which spice is a flower's dried stigmas?", {"Saffron", "Pepper", "Cinnamon", "Salt"},
     "Saffron threads are picked by hand from crocus flowers, three each."},
    {16, "About how many kinds of plants do we know?",
     {"Over 350,000", "About 50", "About 1,000", "Exactly 7"},
     "Scientists know about 380,000 kinds of plant, and find more every year."},
    {16, "Why can grass be mowed again and again?",
     {"It grows from below", "It has no leaves", "It is made of wood", "It is plastic"},
     "Grass grows from near the ground, so cutting the tips does not stop it."},
    {16, "Which tree's leaves are a koala's food?", {"Eucalyptus", "Oak", "Pine", "Apple"},
     "Eucalyptus leaves are tough and poisonous to most animals, not koalas."},
    {16, "Which tree's sap was used in early shop gum?", {"Sapodilla", "Oak", "Apple", "Willow"},
     "Chicle, the sap of the sapodilla tree, was the base of early chewing gum."},
};

constexpr uint16_t ROW_COUNT = sizeof(ROWS) / sizeof(ROWS[0]);

/* ---- Level 1's pictures: the drawn plant, with an arrow at one part ----
 * The four parts the picture shows, in the order BotanyGame draws its arrow
 * at them. Every picture question offers all four, so the wrong answers are
 * exactly the parts a player can confuse. */
constexpr uint8_t PICTURE_PARTS = 4;
constexpr const char* PICTURE_NAMES[PICTURE_PARTS] = {"Flower", "Leaf", "Stem", "Root"};
constexpr const char* PICTURE_WHY[PICTURE_PARTS] = {
    "The flower makes seeds. Its colours call insects to visit.",
    "Leaves catch sunlight and use it to make the plant's food.",
    "The stem holds the plant up and carries water to the leaves.",
    "Roots hold the plant in the soil and drink up water.",
};
constexpr const char* PICTURE_QUESTION = "What is the arrow pointing at?";

/* ---- Level 9: how does this seed travel? ---- */
enum Travel : uint8_t { WIND, WATER, EATEN, HOOKS, BURST, BURIED, TRAVEL_COUNT };
constexpr const char* TRAVEL_NAMES[TRAVEL_COUNT] = {"On the wind",       "Floating on water",
                                                    "Eaten by animals",  "Hooked on fur",
                                                    "A pod bursts open", "Buried by animals"};

struct Seed {
    const char* name;  // plural, as the question says it: "dandelion seeds"
    Travel travel;
    Travel mistaken;   // what it is most often taken for; always offered
    const char* why;
    uint8_t never;     // bit per Travel that is half right, so never offered as wrong
};

constexpr Seed SEEDS[] = {
    {"dandelion seeds", WIND, HOOKS, "Each seed has a fluffy parachute that floats away on the breeze."},
    {"sycamore seeds", WIND, BURST, "Each seed has a wing that spins like a helicopter as it falls."},
    {"thistle seeds", WIND, HOOKS, "Thistle seeds float on soft white down, sometimes a long way."},
    {"milkweed seeds", WIND, HOOKS, "The pod splits, but its silky seeds then drift away on the air.", 1u << BURST},
    {"coconuts", WATER, EATEN, "A coconut's air-filled husk lets it float across the sea to a new beach."},
    {"mangrove seedlings", WATER, BURIED, "They drop into the sea and float until they lodge in mud."},
    {"blackberry seeds", EATEN, HOOKS, "Birds eat the berries, and the seeds come out in droppings far away."},
    {"cherry stones", EATEN, BURST, "Birds swallow cherries or carry them off, and drop the stone elsewhere."},
    {"holly seeds", EATEN, HOOKS, "Birds eat the red berries in winter and spread the seeds."},
    {"burdock burrs", HOOKS, WIND, "Burdock burrs have hooks that catch on fur and socks and ride away."},
    {"cleavers seeds", HOOKS, WATER, "Cleavers seeds are covered in tiny hooks that cling to fur."},
    {"acorns", BURIED, WIND, "Squirrels and jays bury acorns to eat later; forgotten ones can grow."},
    {"hazelnuts", BURIED, BURST, "Squirrels bury hazelnuts in the ground and forget many of them."},
    {"gorse seeds", BURST, WIND, "On hot days gorse pods dry, twist and snap, flinging their seeds."},
    {"balsam seeds", BURST, HOOKS, "Touch a ripe balsam pod and it bursts, firing seeds metres away."},
    {"lupin seeds", BURST, WIND, "Lupin pods dry and twist open, throwing their seeds away."},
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
constexpr const char* GROUP_NAMES[GROUP_COUNT] = {"A flowering plant", "A conifer", "A fern", "A moss"};

struct Member {
    const char* name;  // with its article: "an oak tree"
    Group group;
    const char* why;
};

constexpr Member MEMBERS[] = {
    {"an oak tree", FLOWERING, "Oaks have small flowers, many in dangling catkins; their fruits are acorns."},
    {"grass", FLOWERING, "Grass has tiny, plain flowers that the wind pollinates."},
    {"an apple tree", FLOWERING, "Apple trees cover themselves in blossom, which becomes apples."},
    {"a cactus", FLOWERING, "Cacti grow bright flowers, often for just a short time."},
    {"a sunflower", FLOWERING, "Young sunflower heads turn to follow the Sun across the sky."},
    {"a rose", FLOWERING, "Roses are flowering plants; their red fruits are called hips."},
    {"Spanish moss", FLOWERING, "It is not a moss at all, but a flowering plant related to pineapples."},
    {"a pine tree", CONIFER, "Pine seeds grow under the scales of its woody cones."},
    {"a fir tree", CONIFER, "Fir trees carry their seeds in cones that stand upright on branches."},
    {"a redwood", CONIFER, "Redwoods are giant conifers, with cones only as big as an olive."},
    {"a yew tree", CONIFER, "A yew is a conifer: its red 'berry' is a fleshy cup round one seed."},
    {"bracken", FERN, "Bracken is a fern that covers hillsides, spreading by spores."},
    {"a tree fern", FERN, "A tree fern grows a trunk, but it makes spores, not seeds."},
    {"a maidenhair fern", FERN, "Its delicate fronds have brown spore dots under their edges."},
    {"sphagnum moss", MOSS, "Sphagnum moss soaks up many times its own weight in water."},
    {"haircap moss", MOSS, "Haircap moss grows tiny stalks with spore capsules on top."},
};
constexpr uint8_t MEMBER_COUNT = sizeof(MEMBERS) / sizeof(MEMBERS[0]);

/* ---- Level 14: which part of this food do we eat? ---- */
enum Part : uint8_t { ROOT, STEM, LEAF, FLOWER, FRUIT, SEED, PART_COUNT };
constexpr const char* PART_NAMES[PART_COUNT] = {"The root", "The stem", "The leaves",
                                                "The flower buds", "The fruit", "The seeds"};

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
    {"a carrot", ROOT, STEM, "A carrot is a fat root that stores food for the plant."},
    {"a radish", ROOT, FRUIT, "A radish is a swollen root, crisp and peppery."},
    {"beetroot", ROOT, FRUIT, "Beetroot is a root, so red that it can stain your fingers."},
    {"a turnip", ROOT, STEM, "A turnip is a root that grows partly above the ground."},
    {"a sweet potato", ROOT, STEM, "A sweet potato is a swollen root, but a potato is a stem."},
    {"a potato", STEM, ROOT, "A potato is a swollen underground stem: its eyes sprout new shoots."},
    {"ginger", STEM, ROOT, "Ginger is an underground stem, though it looks like a root."},
    {"asparagus", STEM, LEAF, "Asparagus spears are young stems, picked as they push up in spring."},
    {"sugar cane", STEM, LEAF, "Sugar is squeezed out of the tall stems of sugar cane."},
    {"lettuce", LEAF, STEM, "Lettuce is a bunch of leaves, picked before the plant can flower."},
    {"spinach", LEAF, FLOWER, "Spinach leaves are picked young, while they are soft."},
    {"a cabbage", LEAF, FLOWER, "A cabbage is leaves wrapped tightly round each other in a ball."},
    {"mint", LEAF, FLOWER, "Mint leaves give toothpaste and sweets their cool taste."},
    {"an onion", LEAF, ROOT, "An onion's layers are fleshy leaves wrapped round a short stem.", 1u << STEM},
    {"celery", LEAF, STEM, "A celery stick is a leaf stalk: the leaves grow at its top."},
    {"broccoli", FLOWER, LEAF, "Each little green bump on broccoli is a flower bud, not yet open.", 1u << STEM},
    {"a cauliflower", FLOWER, LEAF, "A cauliflower's white head is a mass of tiny flower buds."},
    {"an artichoke", FLOWER, FRUIT, "An artichoke is a big flower bud. Left to grow, it opens purple."},
    {"a tomato", FRUIT, LEAF, "A tomato grows from a flower and is full of seeds, so it is a fruit.", FRUIT_NEVER},
    {"a cucumber", FRUIT, STEM, "A cucumber grows from a yellow flower and holds seeds: a fruit.", FRUIT_NEVER},
    {"a pumpkin", FRUIT, ROOT, "A pumpkin is a giant fruit: it grew from a flower and holds seeds.", FRUIT_NEVER},
    {"a pepper plant", FRUIT, STEM, "A pepper is a fruit: it grows from a flower, with seeds inside.", FRUIT_NEVER},
    {"an apple", FRUIT, LEAF, "An apple is a fruit: it grows from a flower and has pips inside.", FRUIT_NEVER},
    {"a pea plant", SEED, ROOT, "Peas are seeds. The pod they grow in is the fruit.", (1u << FRUIT) | (1u << LEAF)},
    {"a kidney bean plant", SEED, FRUIT, "Kidney beans are seeds. Green beans are the whole young pod: a fruit."},
    {"a peanut plant", SEED, ROOT, "Peanuts are seeds that grow underground, though they are not roots."},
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

/* A question as the screen shows it. options[0] is the answer; `fact` is the
 * explanation said after any answer. `picture` is the part the drawn plant's
 * arrow points at, or -1 for no picture. */
struct Question {
    char text[TEXT_MAX];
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

/* Question `item` of `level` (item < poolSize(level)). */
inline void make(uint8_t level, uint16_t item, uint32_t seed, Question& q) {
    level = clampLevel(level);
    uint32_t s = seed == 0 ? 0x2545F491u : seed;
    q.picture = -1;
    const uint8_t rows = rowCount(level);
    if (item < rows) {
        uint16_t k = item;
        for (uint16_t i = 0; i < ROW_COUNT; ++i) {
            if (ROWS[i].level != level) continue;
            if (k-- == 0) {
                snprintf(q.text, TEXT_MAX, "%s", ROWS[i].question);
                for (uint8_t o = 0; o < 4; ++o) snprintf(q.options[o], OPTION_MAX, "%s", ROWS[i].options[o]);
                snprintf(q.fact, FACT_MAX, "%s", ROWS[i].why);
                return;
            }
        }
    }
    const uint8_t count = generatedCount(level);
    if (count == 0) {
        make(level, 0, seed, q);
        return;
    }
    const uint8_t g = static_cast<uint8_t>((item - rows) % count);
    switch (level) {
        case 1: {
            q.picture = static_cast<int8_t>(g);
            snprintf(q.text, TEXT_MAX, "%s", PICTURE_QUESTION);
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
            snprintf(q.text, TEXT_MAX, "How do %s travel to new places?", e.name);
            detail::pickOptions(q, TRAVEL_NAMES, TRAVEL_COUNT, e.travel, e.mistaken, s, [&e](uint8_t p) {
                return !travelTooClose(e.travel, static_cast<Travel>(p)) && !(e.never & (1u << p));
            });
            snprintf(q.fact, FACT_MAX, "%s", e.why);
            return;
        }
        case 11: {
            const Member& m = MEMBERS[g];
            snprintf(q.text, TEXT_MAX, "Which group is %s in?", m.name);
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
            snprintf(q.text, TEXT_MAX, "Which part of %s do we eat?", f.name);
            detail::pickOptions(q, PART_NAMES, PART_COUNT, f.part, f.mistaken, s,
                                [&f](uint8_t p) { return !(f.never & (1u << p)); });
            snprintf(q.fact, FACT_MAX, "%s", f.why);
            return;
        }
    }
}

}  // namespace BotanyCourse
