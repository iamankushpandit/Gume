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

/* WHAT ANIMALS TEACHES, LEVEL BY LEVEL.
 *
 * A whole course, not a quiz: a player who climbs every level should
 * understand how animals live, and each level leans on the ones before it.
 * Fourteen levels, 20 to 40 questions each:
 *
 *   1 Animal groups -- which of the six groups an animal is in
 *   2 Babies and parents -- babies' names, and how parents care for them
 *   3 Body parts -- gills, fins, feathers, scales, trunks, talons: their jobs
 *   4 What makes a group -- what defines each, and the tricky ones: whale,
 *     bat, penguin, platypus, shark, spider
 *   5 Moving and breathing -- swimming, flying, hopping, slithering; lungs,
 *     gills, skin and spiracles
 *   6 What animals eat -- herbivores, carnivores, omnivores, teeth
 *   7 Senses -- smell, echoes, heat pits, ultraviolet, whiskers, feet
 *   8 Homes and habitats -- desert, rainforest, ocean, polar, farm
 *   9 Fitting in -- camouflage, hibernation, migration, keeping warm and cool
 *  10 Food chains and webs -- producers, consumers, predators, prey,
 *     scavengers, decomposers, why hunters are few
 *  11 Life cycles -- frog, butterfly, chicken, metamorphosis, mammals
 *  12 How animals talk -- songs, dances, scent trails, warnings, displays
 *  13 Keeping animals safe -- endangered, extinct, habitats lost, helping
 *  14 Amazing animals -- facts worth telling someone about
 *
 * Every question carries its explanation, shown after any answer, right or
 * wrong: one sentence saying WHY, so a wrong answer still teaches.
 *
 * Four levels (1, 2, 6, 8) also GENERATE questions from the tables below -- "What kind of
 * animal is a whale?", "What is a baby kangaroo called?", "Which of these
 * eats only plants?", "Which of these lives in the desert?" -- one per
 * animal, so a player meets every animal in the table rather than a few.
 *
 * The wrong options are the mistakes players make. A whale is offered as a
 * fish, a bat as a bird, a frog as a reptile; a duckling's wrong names are
 * other birds' babies, not a calf. And a wrong option is never also right:
 * a baby duck is a chick as well as a duckling, so "Chick" is never offered
 * wrong for a bird; a polar bear lives by the ocean, so a polar animal is
 * never the wrong answer to an ocean question, nor an ocean animal to a
 * polar one; camels are farmed in some places, so desert and farm never
 * stand against each other. test/host/animals_course_test.cpp checks every
 * one of those for every item and many seeds.
 *
 * Every written question is option 0 right, so the table cannot say a wrong
 * thing by a transposed index; the game shuffles the buttons. Every sentence
 * fits the screen the way Space's do -- the same layout and the same budgets,
 * checked by the same test.
 *
 * Pure C++, no Arduino. Randomness comes in as a number. */
namespace AnimalsCourse {

constexpr uint8_t LEVEL_COUNT = 14;

struct Level {
    const char* name;
};

inline constexpr Level LEVELS[LEVEL_COUNT] = {
    {Lang::key("Animal groups")},       {Lang::key("Babies and parents")},   {Lang::key("Body parts")},
    {Lang::key("What makes a group")},  {Lang::key("Moving and breathing")}, {Lang::key("What animals eat")},
    {Lang::key("Senses")},              {Lang::key("Homes and habitats")},   {Lang::key("Fitting in")},
    {Lang::key("Food chains and webs")}, {Lang::key("Life cycles")},         {Lang::key("How animals talk")},
    {Lang::key("Keeping animals safe")}, {Lang::key("Amazing animals")},
};

/* The four levels made from tables, one question per animal. */
constexpr uint8_t GROUPS_LEVEL = 1;
constexpr uint8_t BABIES_LEVEL = 2;
constexpr uint8_t DIET_LEVEL = 6;
constexpr uint8_t HOMES_LEVEL = 8;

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
    // ---- 1. Animal groups (and one question per animal in GROUP_ANIMALS) ----
    {1, Lang::key("Which of these is a mammal?"), {Lang::key("Whale"), Lang::key("Shark"), Lang::key("Salmon"), Lang::key("Octopus")},
     Lang::key("A whale breathes air and feeds its baby milk, so it is a mammal, not a fish.")},
    {1, Lang::key("Which of these is a bird?"), {Lang::key("Penguin"), Lang::key("Bat"), Lang::key("Butterfly"), Lang::key("Bee")},
     Lang::key("A penguin cannot fly, but it has feathers, so it is a bird. A bat is a mammal.")},
    {1, Lang::key("Which of these is an insect?"), {Lang::key("Ant"), Lang::key("Spider"), Lang::key("Snail"), Lang::key("Worm")},
     Lang::key("An ant has six legs. A spider has eight, so it is not an insect.")},
    {1, Lang::key("Which of these is a reptile?"), {Lang::key("Snake"), Lang::key("Frog"), Lang::key("Worm"), Lang::key("Eel")},
     Lang::key("A snake has dry scales. A frog has smooth, damp skin: it is an amphibian.")},
    {1, Lang::key("Which of these is a fish?"), {Lang::key("Seahorse"), Lang::key("Dolphin"), Lang::key("Whale"), Lang::key("Seal")},
     Lang::key("A seahorse is a small fish that swims upright and breathes with gills.")},
    {1, Lang::key("Which of these is an amphibian?"), {Lang::key("Frog"), Lang::key("Lizard"), Lang::key("Turtle"), Lang::key("Snake")},
     Lang::key("Frogs begin life in water as tadpoles. Lizards, turtles and snakes are reptiles.")},

    // ---- 2. Babies and parents (and one question per animal in BABY_ANIMALS) ----
    {2, Lang::key("What is a baby fish called?"), {Lang::key("Fry"), Lang::key("Cub"), Lang::key("Lamb"), Lang::key("Joey")},
     Lang::key("Baby fish are called fry. Many fish lay hundreds of eggs at once.")},
    {2, Lang::key("Where does a baby kangaroo grow?"), {Lang::key("In a pouch"), Lang::key("In a nest"), Lang::key("In an egg"), Lang::key("In a den")},
     Lang::key("A joey is born as small as a jelly bean and grows in its mother's pouch.")},
    {2, Lang::key("Which baby drinks its mother's milk?"), {Lang::key("A calf"), Lang::key("A chick"), Lang::key("A tadpole"), Lang::key("A duckling")},
     Lang::key("Mammals feed their babies milk. Chicks, tadpoles and ducklings do not.")},
    {2, Lang::key("What are puppies born together called?"), {Lang::key("A litter"), Lang::key("A flock"), Lang::key("A herd"), Lang::key("A school")},
     Lang::key("Puppies or kittens born to one mother at the same time are a litter.")},

    {2, Lang::key("Which father keeps the egg warm all winter?"), {Lang::key("Emperor penguin"), Lang::key("Hen"), Lang::key("Duck"), Lang::key("Owl")},
     Lang::key("An emperor penguin father holds the egg on his feet, under a warm flap of skin, for two months.")},
    {2, Lang::key("Which father carries the babies in a pouch?"), {Lang::key("Seahorse"), Lang::key("Kangaroo"), Lang::key("Koala"), Lang::key("Frog")},
     Lang::key("A male seahorse carries the eggs in his pouch until the babies swim out.")},
    {2, Lang::key("How does a mother cat carry a kitten?"), {Lang::key("By the scruff"), Lang::key("On her back"), Lang::key("In a pouch"), Lang::key("In her paws")},
     Lang::key("She gently holds the loose skin on the back of its neck, and the kitten goes still.")},
    {2, Lang::key("What do baby birds eat in the nest?"), {Lang::key("Food from parents"), Lang::key("Milk"), Lang::key("Grass they find"), Lang::key("Nothing")},
     Lang::key("Parent birds bring food to the nest many times a day until the chicks can fly.")},
    {2, Lang::key("Which baby rides on its mother's back?"), {Lang::key("Koala joey"), Lang::key("Calf"), Lang::key("Duckling"), Lang::key("Tadpole")},
     Lang::key("An older koala joey leaves the pouch and rides around on its mother's back.")},
    {2, Lang::key("Which mother lays her eggs and leaves them?"), {Lang::key("Sea turtle"), Lang::key("Penguin"), Lang::key("Hen"), Lang::key("Swan")},
     Lang::key("A sea turtle buries her eggs in the sand, and the babies find the sea on their own.")},

    // ---- 3. Body parts ----
    {3, Lang::key("What do fish use to breathe under water?"), {Lang::key("Gills"), Lang::key("Lungs"), Lang::key("Fins"), Lang::key("Scales")},
     Lang::key("Gills take oxygen out of the water as it flows over them.")},
    {3, Lang::key("What do fish use to swim and steer?"), {Lang::key("Fins"), Lang::key("Gills"), Lang::key("Feathers"), Lang::key("Claws")},
     Lang::key("A fish's tail fin pushes it along, and its other fins steer and balance.")},
    {3, Lang::key("What covers a bird's body?"), {Lang::key("Feathers"), Lang::key("Fur"), Lang::key("Scales"), Lang::key("A shell")},
     Lang::key("Feathers keep a bird warm and dry and help it fly. Only birds have them.")},
    {3, Lang::key("What covers a snake's body?"), {Lang::key("Scales"), Lang::key("Feathers"), Lang::key("Fur"), Lang::key("Slime")},
     Lang::key("Dry scales protect a snake's skin. It sheds its old skin as it grows.")},
    {3, Lang::key("What keeps a bear warm in winter?"), {Lang::key("Thick fur"), Lang::key("Feathers"), Lang::key("Scales"), Lang::key("Gills")},
     Lang::key("Thick fur traps warm air next to the bear's skin.")},
    {3, Lang::key("What does a bird use to fly?"), {Lang::key("Wings"), Lang::key("Fins"), Lang::key("Gills"), Lang::key("Its beak")},
     Lang::key("Birds flap their wings to fly. Bats and many insects have wings too.")},
    {3, Lang::key("What does an elephant use to drink?"), {Lang::key("Its trunk"), Lang::key("Its tusks"), Lang::key("Its ears"), Lang::key("Its tail")},
     Lang::key("An elephant sucks water up its trunk, then squirts it into its mouth.")},
    {3, Lang::key("What does a turtle carry on its back?"), {Lang::key("A shell"), Lang::key("A pouch"), Lang::key("A fin"), Lang::key("A nest")},
     Lang::key("A turtle's shell is part of its skeleton, so it can never climb out of it.")},
    {3, Lang::key("What does a bird use to pick up food?"), {Lang::key("Its beak"), Lang::key("Its wings"), Lang::key("Its tail"), Lang::key("Its feathers")},
     Lang::key("Beaks come in many shapes: a hooked beak tears meat, a long thin one sips.")},
    {3, Lang::key("What does a cat use its whiskers for?"), {Lang::key("Feeling its way"), Lang::key("Eating"), Lang::key("Hearing sounds"), Lang::key("Swimming")},
     Lang::key("Whiskers feel tiny movements in the air, so a cat can sense what is near.")},
    {3, Lang::key("What does an insect use its feelers for?"), {Lang::key("Touch and smell"), Lang::key("Flying"), Lang::key("Eating"), Lang::key("Walking")},
     Lang::key("Feelers, or antennae, help an insect touch, smell and find its way.")},
    {3, Lang::key("What helps a duck to swim?"), {Lang::key("Webbed feet"), Lang::key("Long claws"), Lang::key("A trunk"), Lang::key("Gills")},
     Lang::key("Skin between a duck's toes pushes on the water like a paddle.")},
    {3, Lang::key("What is stored in a camel's hump?"), {Lang::key("Fat"), Lang::key("Water"), Lang::key("Milk"), Lang::key("Air")},
     Lang::key("A camel's hump stores fat, not water: food for long trips across the desert.")},
    {3, Lang::key("Why does a giraffe have a long neck?"), {Lang::key("To reach high leaves"), Lang::key("To swim"), Lang::key("To dig"), Lang::key("To keep warm")},
     Lang::key("A long neck lets a giraffe eat the leaves at the tops of trees.")},
    {3, Lang::key("What does an eagle grab its food with?"), {Lang::key("Talons"), Lang::key("Its beak"), Lang::key("Its wings"), Lang::key("Feathers")},
     Lang::key("Talons are an eagle's sharp, hooked claws, strong enough to grip a fish.")},
    {3, Lang::key("What does a hedgehog have on its back?"), {Lang::key("Spines"), Lang::key("Feathers"), Lang::key("Scales"), Lang::key("A shell")},
     Lang::key("A hedgehog's spines are stiff hairs. Rolled in a ball, they point every way.")},

    {3, Lang::key("What does a rhino use its horn for?"), {Lang::key("Defending itself"), Lang::key("Hearing sounds"), Lang::key("Breathing"), Lang::key("Swimming")},
     Lang::key("A rhino's horn is made of keratin, like your fingernails, and keeps danger away.")},
    {3, Lang::key("What are an elephant's tusks?"), {Lang::key("Long teeth"), Lang::key("Horns"), Lang::key("Bones of the nose"), Lang::key("Claws")},
     Lang::key("Tusks are giant front teeth that keep growing. Elephants use them to dig and lift.")},
    {3, Lang::key("What does a woodpecker use its beak for?"), {Lang::key("Drilling into wood"), Lang::key("Swimming"), Lang::key("Digging sand"), Lang::key("Catching fish")},
     Lang::key("A woodpecker drills into trees to find insects and to make a hole for its nest.")},
    {3, Lang::key("What does a frog use its long tongue for?"), {Lang::key("Catching insects"), Lang::key("Breathing"), Lang::key("Smelling"), Lang::key("Swimming")},
     Lang::key("A frog's sticky tongue flicks out and snaps an insect back in the blink of an eye.")},
    {3, Lang::key("What does a kangaroo use its big tail for?"), {Lang::key("Balance"), Lang::key("Swimming"), Lang::key("Flying"), Lang::key("Digging")},
     Lang::key("A kangaroo leans on its strong tail to balance, and can even stand on it.")},
    {3, Lang::key("What does a spider monkey use its tail for?"), {Lang::key("Holding branches"), Lang::key("Swimming"), Lang::key("Digging"), Lang::key("Hearing sounds")},
     Lang::key("A spider monkey's tail can grip a branch like an extra hand.")},
    {3, Lang::key("What does a crab use its claws for?"), {Lang::key("Grabbing food"), Lang::key("Breathing"), Lang::key("Swimming"), Lang::key("Seeing")},
     Lang::key("A crab's claws pinch, crush and carry food, and scare off enemies.")},
    {3, Lang::key("What does a beaver use its big front teeth for?"), {Lang::key("Cutting down trees"), Lang::key("Catching fish"), Lang::key("Digging sand"), Lang::key("Drinking")},
     Lang::key("A beaver's front teeth never stop growing, so gnawing wood keeps them short.")},
    {3, Lang::key("What does a pelican's pouch hold?"), {Lang::key("Fish and water"), Lang::key("Eggs"), Lang::key("Babies"), Lang::key("Air")},
     Lang::key("A pelican scoops up fish in the pouch under its beak, then lets the water drain out.")},
    {3, Lang::key("What are a fish's scales for?"), {Lang::key("Protection"), Lang::key("Flying"), Lang::key("Hearing sounds"), Lang::key("Making milk")},
     Lang::key("Scales overlap like the tiles on a roof and protect the fish's body.")},

    // ---- 4. What makes a group ----
    {4, Lang::key("Which animals have feathers?"), {Lang::key("Birds"), Lang::key("Fish"), Lang::key("Reptiles"), Lang::key("Mammals")},
     Lang::key("Every bird has feathers, and no other animal alive today does.")},
    {4, Lang::key("Which animals feed their babies milk?"), {Lang::key("Mammals"), Lang::key("Birds"), Lang::key("Reptiles"), Lang::key("Insects")},
     Lang::key("Mammals feed their babies milk, and they have hair or fur.")},
    {4, Lang::key("How many legs does an insect have?"), {Lang::key("Six"), Lang::key("Eight"), Lang::key("Four"), Lang::key("Ten")},
     Lang::key("Every insect has six legs and a body in three parts.")},
    {4, Lang::key("How many legs does a spider have?"), {Lang::key("Eight"), Lang::key("Six"), Lang::key("Four"), Lang::key("Ten")},
     Lang::key("A spider has eight legs, so it is not an insect. It is an arachnid.")},
    {4, Lang::key("How many body parts does an insect have?"), {Lang::key("Three"), Lang::key("Two"), Lang::key("Four"), Lang::key("Six")},
     Lang::key("An insect's body has three parts: a head, a thorax and an abdomen.")},
    {4, Lang::key("Which animals breathe with gills all their lives?"), {Lang::key("Fish"), Lang::key("Mammals"), Lang::key("Birds"), Lang::key("Reptiles")},
     Lang::key("Fish keep their gills for life. Tadpoles have gills too, then lose them.")},
    {4, Lang::key("Which animals have dry, scaly skin?"), {Lang::key("Reptiles"), Lang::key("Amphibians"), Lang::key("Mammals"), Lang::key("Fish")},
     Lang::key("Reptiles have dry scales. Amphibians have smooth, damp skin.")},
    {4, Lang::key("Which animals start in water, then breathe air?"), {Lang::key("Amphibians"), Lang::key("Fish"), Lang::key("Birds"), Lang::key("Mammals")},
     Lang::key("Amphibians hatch in water with gills, then grow lungs. Amphibian means both lives.")},
    {4, Lang::key("Which mammal can fly?"), {Lang::key("Bat"), Lang::key("Eagle"), Lang::key("Moth"), Lang::key("Penguin")},
     Lang::key("Bats are the only mammals that truly fly. Their wings are made of skin.")},
    {4, Lang::key("Which mammal lays eggs?"), {Lang::key("Platypus"), Lang::key("Kangaroo"), Lang::key("Dolphin"), Lang::key("Bat")},
     Lang::key("The platypus and the echidna are the only mammals that lay eggs.")},
    {4, Lang::key("Which bird cannot fly?"), {Lang::key("Ostrich"), Lang::key("Eagle"), Lang::key("Owl"), Lang::key("Robin")},
     Lang::key("An ostrich is too heavy to fly, but it runs faster than any other bird.")},
    {4, Lang::key("What do all birds lay?"), {Lang::key("Eggs"), Lang::key("Seeds"), Lang::key("Tadpoles"), Lang::key("Pups")},
     Lang::key("All birds lay eggs with hard shells, and most keep them warm in a nest.")},
    {4, Lang::key("Which of these has a backbone?"), {Lang::key("Frog"), Lang::key("Worm"), Lang::key("Jellyfish"), Lang::key("Snail")},
     Lang::key("Fish, amphibians, reptiles, birds and mammals have backbones. Worms do not.")},
    {4, Lang::key("Which animals keep warm inside, in any weather?"), {Lang::key("Birds and mammals"), Lang::key("Fish and frogs"), Lang::key("Snakes and lizards"), Lang::key("Insects")},
     Lang::key("Birds and mammals make their own heat, so their bodies stay warm in the cold.")},
    {4, Lang::key("Why does a lizard lie in the sun?"), {Lang::key("To warm up"), Lang::key("To sleep"), Lang::key("To hide"), Lang::key("To find water")},
     Lang::key("Reptiles cannot make their own heat, so they warm up in the sun.")},

    {4, Lang::key("Why is a whale a mammal, not a fish?"), {Lang::key("It breathes air"), Lang::key("It swims"), Lang::key("It is big"), Lang::key("It has fins")},
     Lang::key("Whales breathe air through a blowhole and feed their babies milk, like all mammals.")},
    {4, Lang::key("Why is a penguin a bird?"), {Lang::key("It has feathers"), Lang::key("It swims"), Lang::key("It eats fish"), Lang::key("Black and white")},
     Lang::key("Penguins cannot fly, but they have feathers and lay eggs, so they are birds.")},
    {4, Lang::key("Why is a bat a mammal, not a bird?"), {Lang::key("It has fur"), Lang::key("It can fly"), Lang::key("It has wings"), Lang::key("It eats insects")},
     Lang::key("Bats have fur and feed their babies milk. Birds have feathers instead.")},
    {4, Lang::key("What is unusual about a platypus?"), {Lang::key("It lays eggs"), Lang::key("It has gills"), Lang::key("It has feathers"), Lang::key("It cannot swim")},
     Lang::key("The platypus is a mammal with fur that feeds its babies milk, yet it lays eggs.")},
    {4, Lang::key("Why is a shark a fish?"), {Lang::key("It has gills"), Lang::key("It is big"), Lang::key("It has teeth"), Lang::key("It swims fast")},
     Lang::key("A shark breathes with gills all its life, so it is a fish, not a mammal.")},
    {4, Lang::key("Which group has smooth, damp skin?"), {Lang::key("Amphibians"), Lang::key("Reptiles"), Lang::key("Birds"), Lang::key("Insects")},
     Lang::key("Amphibians like frogs keep their skin damp, and can even breathe through it.")},
    {4, Lang::key("Which animals wear their skeleton outside?"), {Lang::key("Insects"), Lang::key("Mammals"), Lang::key("Birds"), Lang::key("Fish")},
     Lang::key("An insect's hard outer skeleton covers it like a suit of armour.")},
    {4, Lang::key("Which group lays eggs with leathery shells?"), {Lang::key("Reptiles"), Lang::key("Mammals"), Lang::key("Birds"), Lang::key("Fish")},
     Lang::key("Most reptiles lay soft, leathery eggs, often buried in sand or soil. Birds' are hard.")},
    {4, Lang::key("Which of these has no backbone?"), {Lang::key("Insect"), Lang::key("Bird"), Lang::key("Fish"), Lang::key("Mammal")},
     Lang::key("Animals with no backbone, like insects, worms and snails, are called invertebrates.")},
    {4, Lang::key("Is a spider an insect?"), {Lang::key("No, it has 8 legs"), Lang::key("Yes"), Lang::key("Only some"), Lang::key("Only the babies")},
     Lang::key("Spiders have eight legs and two body parts. Insects have six legs and three.")},

    // ---- 5. Moving and breathing ----
    {5, Lang::key("How does a snake move without legs?"), {Lang::key("By wriggling"), Lang::key("By hopping"), Lang::key("By flying"), Lang::key("By rolling")},
     Lang::key("A snake pushes its belly scales against the ground and wriggles along in waves.")},
    {5, Lang::key("How does a kangaroo get about?"), {Lang::key("By hopping"), Lang::key("By crawling"), Lang::key("By swimming"), Lang::key("By flying")},
     Lang::key("A kangaroo hops on its big back legs, using its tail to balance.")},
    {5, Lang::key("How does a fish push through water?"), {Lang::key("Swinging its tail"), Lang::key("Flapping wings"), Lang::key("On legs"), Lang::key("Hopping")},
     Lang::key("A fish swings its tail from side to side to push itself through the water.")},
    {5, Lang::key("What makes a bird's wings flap?"), {Lang::key("Chest muscles"), Lang::key("Its beak"), Lang::key("Its feet"), Lang::key("The wind")},
     Lang::key("Strong chest muscles flap a bird's wings, and light bones help it lift off.")},
    {5, Lang::key("Why are a bird's bones so light?"), {Lang::key("They are hollow"), Lang::key("They are small"), Lang::key("They are soft"), Lang::key("They are wet")},
     Lang::key("Many bird bones are hollow inside, with thin struts that keep them strong.")},
    {5, Lang::key("How does an octopus move fast?"), {Lang::key("Squirting water"), Lang::key("Running"), Lang::key("Flapping wings"), Lang::key("Rolling")},
     Lang::key("An octopus shoots water out of a tube, which pushes it the other way like a jet.")},
    {5, Lang::key("Which animal swings through trees by its arms?"), {Lang::key("Gibbon"), Lang::key("Cow"), Lang::key("Penguin"), Lang::key("Snail")},
     Lang::key("A gibbon swings from branch to branch on its long arms.")},
    {5, Lang::key("How does a snail move?"), {Lang::key("On one foot"), Lang::key("On six legs"), Lang::key("By hopping"), Lang::key("By flying")},
     Lang::key("A snail glides along on one big, muscly foot, over a trail of slime.")},
    {5, Lang::key("Which animal glides but cannot truly fly?"), {Lang::key("Flying squirrel"), Lang::key("Bat"), Lang::key("Eagle"), Lang::key("Bee")},
     Lang::key("A flying squirrel spreads flaps of skin between its legs to glide from tree to tree.")},
    {5, Lang::key("How does a penguin swim?"), {Lang::key("Flapping flippers"), Lang::key("Kicking only"), Lang::key("Wriggling"), Lang::key("On legs")},
     Lang::key("A penguin's wings are stiff flippers, so it flies through the water instead of the air.")},
    {5, Lang::key("What keeps a duck afloat and dry?"), {Lang::key("Oily feathers"), Lang::key("Heavy bones"), Lang::key("Big ears"), Lang::key("A long tail")},
     Lang::key("A duck's oily feathers keep water out and trap air, so it floats.")},
    {5, Lang::key("Why does a dolphin come up to the surface?"), {Lang::key("To breathe air"), Lang::key("To eat grass"), Lang::key("To lay eggs"), Lang::key("To sleep on land")},
     Lang::key("A dolphin is a mammal, so it must come up to breathe through its blowhole.")},
    {5, Lang::key("What do fish take from water to breathe?"), {Lang::key("Oxygen"), Lang::key("Salt"), Lang::key("Sand"), Lang::key("Light")},
     Lang::key("Water holds oxygen. A fish's gills take it out as the water flows through them.")},
    {5, Lang::key("What do mammals breathe with?"), {Lang::key("Lungs"), Lang::key("Gills"), Lang::key("Feathers"), Lang::key("Scales")},
     Lang::key("Mammals, birds and reptiles all breathe air into lungs.")},
    {5, Lang::key("Where is a whale's nose?"), {Lang::key("On top of its head"), Lang::key("At its tail"), Lang::key("Under its fin"), Lang::key("It has none")},
     Lang::key("A whale's nose is a blowhole on top of its head, so it can breathe at the surface.")},
    {5, Lang::key("How does an insect breathe?"), {Lang::key("Through tiny holes"), Lang::key("With gills"), Lang::key("With a nose"), Lang::key("It does not")},
     Lang::key("Insects breathe through tiny holes along their sides, called spiracles.")},
    {5, Lang::key("How can a frog breathe under water?"), {Lang::key("Through its skin"), Lang::key("With gills"), Lang::key("With a snorkel"), Lang::key("It cannot")},
     Lang::key("A frog's thin, damp skin lets oxygen in, so it can stay under water for a while.")},
    {5, Lang::key("How does a tadpole breathe?"), {Lang::key("With gills"), Lang::key("With lungs"), Lang::key("Through its nose"), Lang::key("It does not")},
     Lang::key("A tadpole breathes with gills, like a fish, until it grows lungs.")},
    {5, Lang::key("How long can a sperm whale hold its breath?"), {Lang::key("Over an hour"), Lang::key("A minute"), Lang::key("Ten seconds"), Lang::key("A whole day")},
     Lang::key("Sperm whales dive deep for food and can stay under for more than an hour.")},
    {5, Lang::key("Which animal can walk upside down on a ceiling?"), {Lang::key("Gecko"), Lang::key("Cow"), Lang::key("Horse"), Lang::key("Penguin")},
     Lang::key("Millions of tiny hairs on a gecko's toes cling to almost any surface.")},
    {5, Lang::key("Which bird is fastest in a dive?"), {Lang::key("Peregrine falcon"), Lang::key("Ostrich"), Lang::key("Penguin"), Lang::key("Chicken")},
     Lang::key("A peregrine falcon dives at over 300 km an hour, faster than any other animal.")},
    {5, Lang::key("What helps a shark stay up in the water?"), {Lang::key("An oily liver"), Lang::key("Air bubbles"), Lang::key("Light feathers"), Lang::key("Big ears")},
     Lang::key("A shark's big, oily liver is lighter than water, and swimming keeps it up too.")},
    {5, Lang::key("How does an earthworm move?"), {Lang::key("Stretch and squeeze"), Lang::key("Hopping"), Lang::key("Flapping wings"), Lang::key("On legs")},
     Lang::key("An earthworm stretches its front forward, then pulls its back end up behind it.")},
    {5, Lang::key("How does a frog jump so far?"), {Lang::key("Long back legs"), Lang::key("Big ears"), Lang::key("A long tail"), Lang::key("Strong wings")},
     Lang::key("A frog's long, strong back legs push it many times its own length.")},

    // ---- 6. What animals eat (and one question per animal in DIET_ANIMALS) ----
    {6, Lang::key("What is an animal that eats only plants?"), {Lang::key("A herbivore"), Lang::key("A carnivore"), Lang::key("An omnivore"), Lang::key("A predator")},
     Lang::key("Herbivores eat plants: grass, leaves, fruit or seeds.")},
    {6, Lang::key("What is an animal that eats only meat?"), {Lang::key("A carnivore"), Lang::key("A herbivore"), Lang::key("An omnivore"), Lang::key("A producer")},
     Lang::key("A carnivore eats other animals. Its sharp teeth are made for tearing meat.")},
    {6, Lang::key("What eats both plants and meat?"), {Lang::key("An omnivore"), Lang::key("A herbivore"), Lang::key("A carnivore"), Lang::key("A producer")},
     Lang::key("Omnivores eat both: a bear eats berries and fish.")},
    {6, Lang::key("What are a cow's flat back teeth for?"), {Lang::key("Grinding plants"), Lang::key("Tearing meat"), Lang::key("Cracking shells"), Lang::key("Catching fish")},
     Lang::key("Flat teeth grind tough grass. Sharp teeth, like a lion's, tear meat.")},
    {6, Lang::key("What does a giant panda eat most?"), {Lang::key("Bamboo"), Lang::key("Fish"), Lang::key("Honey"), Lang::key("Meat")},
     Lang::key("A giant panda eats bamboo for over ten hours a day.")},
    {6, Lang::key("What does a koala eat?"), {Lang::key("Eucalyptus leaves"), Lang::key("Fish"), Lang::key("Insects"), Lang::key("Bamboo")},
     Lang::key("Koalas eat almost nothing but eucalyptus leaves, and sleep most of the day.")},
    {6, Lang::key("What do bees collect from flowers?"), {Lang::key("Nectar and pollen"), Lang::key("Seeds"), Lang::key("Water"), Lang::key("Leaves")},
     Lang::key("Bees make honey from nectar and feed pollen to their young.")},

    // ---- 7. Senses ----
    {7, Lang::key("Which sense does a dog use most?"), {Lang::key("Smell"), Lang::key("Taste"), Lang::key("Sight"), Lang::key("Touch")},
     Lang::key("A dog's nose is far better than ours: it can follow a smell for a long way.")},
    {7, Lang::key("How does a bat find its way in the dark?"), {Lang::key("With echoes"), Lang::key("With a light"), Lang::key("By taste"), Lang::key("By touch")},
     Lang::key("A bat squeaks and listens for the echoes that bounce back off things around it.")},
    {7, Lang::key("What helps an owl hunt in the dark?"), {Lang::key("Sharp hearing"), Lang::key("A long tail"), Lang::key("Bright colors"), Lang::key("Sharp teeth")},
     Lang::key("An owl's flat face funnels sound to its ears, so it can hear a mouse under snow.")},
    {7, Lang::key("What does a snake smell with?"), {Lang::key("Its tongue"), Lang::key("Its ears"), Lang::key("Its tail"), Lang::key("Its scales")},
     Lang::key("A snake flicks its tongue to collect smells and carries them into its mouth.")},
    {7, Lang::key("Why are a rabbit's eyes on the sides of its head?"), {Lang::key("To see danger"), Lang::key("To see colors"), Lang::key("To sleep"), Lang::key("To smell")},
     Lang::key("Eyes on the sides let a rabbit see almost all the way round and spot danger.")},
    {7, Lang::key("Why do hunters often have eyes at the front?"), {Lang::key("To judge distance"), Lang::key("To see behind"), Lang::key("To sleep"), Lang::key("To look kind")},
     Lang::key("Two eyes facing forward help a hunter tell exactly how far away its prey is.")},
    {7, Lang::key("What does a butterfly taste with?"), {Lang::key("Its feet"), Lang::key("Its wings"), Lang::key("Its eyes"), Lang::key("Its tail")},
     Lang::key("A butterfly tastes with its feet, so it knows a leaf is right as soon as it lands.")},
    {7, Lang::key("What can a shark smell from far away?"), {Lang::key("A drop of blood"), Lang::key("Music"), Lang::key("Colors"), Lang::key("Clouds")},
     Lang::key("Sharks can smell a tiny amount of blood in the water from a long way off.")},
    {7, Lang::key("How does a mole find worms underground?"), {Lang::key("Touch and smell"), Lang::key("Sharp eyes"), Lang::key("Echoes"), Lang::key("A light")},
     Lang::key("Moles can hardly see, so they find worms by touch and smell.")},
    {7, Lang::key("What can a bee see that we cannot?"), {Lang::key("Ultraviolet light"), Lang::key("Sound"), Lang::key("Wind"), Lang::key("Smells")},
     Lang::key("Bees see ultraviolet light, which shows patterns on flowers that point to the nectar.")},
    {7, Lang::key("What can an elephant feel through its feet?"), {Lang::key("Rumbles far away"), Lang::key("Rain on its back"), Lang::key("Its heartbeat"), Lang::key("Music")},
     Lang::key("Elephants can feel deep rumbles in the ground made by other elephants far off.")},
    {7, Lang::key("Which bird can see well at night?"), {Lang::key("Owl"), Lang::key("Chicken"), Lang::key("Pigeon"), Lang::key("Robin")},
     Lang::key("An owl's huge eyes gather what little light there is, so it can see at night.")},
    {7, Lang::key("Why does a dog sniff the ground?"), {Lang::key("To read smells"), Lang::key("To eat dirt"), Lang::key("To sleep"), Lang::key("To hear")},
     Lang::key("Smells on the ground tell a dog who passed by, and where they went.")},
    {7, Lang::key("What can a pit viper sense in the dark?"), {Lang::key("Body heat"), Lang::key("Colors"), Lang::key("Music"), Lang::key("Wind")},
     Lang::key("Pits on a viper's face sense warmth, so it can find a warm mouse in the dark.")},
    {7, Lang::key("What can an eagle see from high up?"), {Lang::key("A rabbit far below"), Lang::key("Only clouds"), Lang::key("Nothing at all"), Lang::key("Only the sun")},
     Lang::key("An eagle sees far more sharply than we do, so it spots prey from high in the sky.")},
    {7, Lang::key("How does a fish feel movement in water?"), {Lang::key("A line on each side"), Lang::key("Its teeth"), Lang::key("Its fins"), Lang::key("Its tail")},
     Lang::key("A line of tiny sensors along each side of a fish feels movement in the water.")},
    {7, Lang::key("Which animal has the biggest eyes?"), {Lang::key("Giant squid"), Lang::key("Elephant"), Lang::key("Whale shark"), Lang::key("Owl")},
     Lang::key("A giant squid's eyes can be as big as a dinner plate.")},
    {7, Lang::key("How many eyes does a spider usually have?"), {Lang::key("Eight"), Lang::key("Two"), Lang::key("Four"), Lang::key("Six")},
     Lang::key("Most spiders have eight eyes, though many of them still do not see very well.")},
    {7, Lang::key("How does a cat listen hard?"), {Lang::key("Turns its ears"), Lang::key("Folds its ears"), Lang::key("Shuts its eyes"), Lang::key("Sniffs")},
     Lang::key("A cat can turn each ear on its own, to catch sounds from every direction.")},
    {7, Lang::key("What helps a catfish find food in mud?"), {Lang::key("Its whiskers"), Lang::key("Its scales"), Lang::key("Its tail"), Lang::key("Its fins")},
     Lang::key("A catfish's whiskers, called barbels, can taste and feel in murky water.")},

    // ---- 8. Homes and habitats (and one question per animal in HOME_ANIMALS) ----
    {8, Lang::key("What is an animal's habitat?"), {Lang::key("Where it lives"), Lang::key("What it eats"), Lang::key("Its baby"), Lang::key("Its name")},
     Lang::key("A habitat is an animal's home, with the food, water and shelter it needs.")},
    {8, Lang::key("Which home is the driest?"), {Lang::key("Desert"), Lang::key("Rainforest"), Lang::key("Ocean"), Lang::key("Pond")},
     Lang::key("Deserts get very little rain. Some are hot by day and cold at night.")},
    {8, Lang::key("Which home is warm and wet all year?"), {Lang::key("Rainforest"), Lang::key("Desert"), Lang::key("Polar ice"), Lang::key("Mountain top")},
     Lang::key("Rainforests get rain most days and hold more kinds of animal than anywhere on land.")},
    {8, Lang::key("Where does a beaver build its home?"), {Lang::key("In a river"), Lang::key("In a tree"), Lang::key("In the sand"), Lang::key("On a farm")},
     Lang::key("A beaver builds a lodge of sticks and mud in the water.")},

    // ---- 9. Fitting in: staying safe, warm and cool ----
    {9, Lang::key("What is sleeping through the winter called?"), {Lang::key("Hibernation"), Lang::key("Migration"), Lang::key("Camouflage"), Lang::key("Hatching")},
     Lang::key("A hibernating animal slows right down and lives on the fat it stored up.")},
    {9, Lang::key("What is a long journey made every year called?"), {Lang::key("Migration"), Lang::key("Hibernation"), Lang::key("Camouflage"), Lang::key("Hatching")},
     Lang::key("Many birds migrate to warmer places for the winter and come back in spring.")},
    {9, Lang::key("What is it called when an animal blends in?"), {Lang::key("Camouflage"), Lang::key("Migration"), Lang::key("Hibernation"), Lang::key("Hatching")},
     Lang::key("Camouflage hides an animal by making it look like the things around it.")},
    {9, Lang::key("Why is a polar bear's fur white?"), {Lang::key("To hide in snow"), Lang::key("To keep cool"), Lang::key("To look clean"), Lang::key("To scare others")},
     Lang::key("White fur blends in with snow and ice, so seals do not see the bear coming.")},
    {9, Lang::key("Which animal can change the color of its skin?"), {Lang::key("Chameleon"), Lang::key("Cow"), Lang::key("Elephant"), Lang::key("Horse")},
     Lang::key("A chameleon changes color to show its mood, to warm up or cool down, and to hide.")},
    {9, Lang::key("Which animal hibernates?"), {Lang::key("Hedgehog"), Lang::key("Cow"), Lang::key("Horse"), Lang::key("Penguin")},
     Lang::key("A hedgehog curls up in a nest of leaves and sleeps through the winter.")},
    {9, Lang::key("Which bird migrates the furthest?"), {Lang::key("Arctic tern"), Lang::key("Chicken"), Lang::key("Ostrich"), Lang::key("Penguin")},
     Lang::key("Arctic terns fly from the Arctic to the Antarctic and back every year.")},
    {9, Lang::key("How does a camel keep sand out of its eyes?"), {Lang::key("Long eyelashes"), Lang::key("Webbed feet"), Lang::key("Gills"), Lang::key("Feathers")},
     Lang::key("Long eyelashes, and nostrils it can close, keep blowing sand out.")},
    {9, Lang::key("What keeps a whale warm in icy water?"), {Lang::key("Blubber"), Lang::key("Feathers"), Lang::key("Scales"), Lang::key("Gills")},
     Lang::key("Blubber is a thick layer of fat under the skin that holds in heat.")},
    {9, Lang::key("How does a skunk keep enemies away?"), {Lang::key("A bad smell"), Lang::key("Sharp teeth"), Lang::key("A loud roar"), Lang::key("Running fast")},
     Lang::key("A skunk sprays a smell so strong that most enemies leave it alone.")},
    {9, Lang::key("How does a hedgehog protect itself?"), {Lang::key("Rolls into a ball"), Lang::key("Changes color"), Lang::key("Flies away"), Lang::key("Swims away")},
     Lang::key("A hedgehog rolls into a ball, and its spines point out all round.")},
    {9, Lang::key("What is an animal that is awake at night called?"), {Lang::key("Nocturnal"), Lang::key("Herbivore"), Lang::key("Migrating"), Lang::key("Hibernating")},
     Lang::key("Owls, bats and hedgehogs are nocturnal: they sleep by day and wake at night.")},
    {9, Lang::key("Why do geese fly in a V shape?"), {Lang::key("To save energy"), Lang::key("To look nice"), Lang::key("To keep warm"), Lang::key("To find food")},
     Lang::key("Each goose rides on air stirred up by the one in front, which saves effort.")},
    {9, Lang::key("How does a stick insect hide?"), {Lang::key("It looks like a twig"), Lang::key("It digs a hole"), Lang::key("It swims away"), Lang::key("It changes color")},
     Lang::key("A stick insect is long, thin and brown, so birds take it for a twig.")},
    {9, Lang::key("Why does a fennec fox have big ears?"), {Lang::key("To lose heat"), Lang::key("To fly"), Lang::key("To dig"), Lang::key("To swim")},
     Lang::key("Its huge ears let heat out to keep it cool, and hear prey under the sand.")},
    {9, Lang::key("Which animal stores food for winter?"), {Lang::key("Squirrel"), Lang::key("Cow"), Lang::key("Shark"), Lang::key("Butterfly")},
     Lang::key("Squirrels bury nuts before winter and dig them up when food is hard to find.")},

    {9, Lang::key("How does a dog cool down?"), {Lang::key("Panting"), Lang::key("Sweating fur"), Lang::key("Shivering"), Lang::key("Growling")},
     Lang::key("A dog pants with its tongue out, and the wet air carries heat away.")},
    {9, Lang::key("How does an elephant cool off?"), {Lang::key("Flapping its ears"), Lang::key("Growing fur"), Lang::key("Shivering"), Lang::key("Hibernating")},
     Lang::key("Blood cools as it flows through an elephant's big, thin ears when they flap.")},
    {9, Lang::key("Why do emperor penguins huddle together?"), {Lang::key("To keep warm"), Lang::key("To hide"), Lang::key("To sleep"), Lang::key("To fight")},
     Lang::key("Emperor penguins huddle in big groups and take turns in the warm middle.")},
    {9, Lang::key("How do many desert animals avoid the heat?"), {Lang::key("Come out at night"), Lang::key("Grow thick fur"), Lang::key("Lie in the sun"), Lang::key("Swim")},
     Lang::key("Many desert animals hide in burrows by day and come out in the cool of the night.")},
    {9, Lang::key("Why do many birds fly far away for winter?"), {Lang::key("To find food"), Lang::key("To find snow"), Lang::key("To sleep"), Lang::key("To lose weight")},
     Lang::key("In winter insects and seeds are hard to find, so many birds fly to warmer places.")},
    {9, Lang::key("How does a lizard cool down?"), {Lang::key("Moves into shade"), Lang::key("Grows fur"), Lang::key("Takes off its scales"), Lang::key("Flaps its ears")},
     Lang::key("A lizard makes no heat of its own, so it moves between sun and shade.")},
    {9, Lang::key("What happens to an arctic fox's fur in winter?"), {Lang::key("It turns white"), Lang::key("It falls out"), Lang::key("It turns red"), Lang::key("It gets shorter")},
     Lang::key("An arctic fox's coat turns white in winter and brown in summer, to match the ground.")},
    {9, Lang::key("Why do humpback whales swim to warm seas?"), {Lang::key("To have their calves"), Lang::key("To find ice"), Lang::key("To hibernate"), Lang::key("To lay eggs")},
     Lang::key("Humpbacks feed in cold seas, then swim to warm water to have their babies.")},
    {9, Lang::key("Which animal's stripes hide it in tall grass?"), {Lang::key("Tiger"), Lang::key("Flamingo"), Lang::key("Polar bear"), Lang::key("Parrot")},
     Lang::key("A tiger's stripes break up its shape among the shadows of tall grass.")},
    {9, Lang::key("What does a bear do before its winter sleep?"), {Lang::key("Eats a lot"), Lang::key("Builds a boat"), Lang::key("Flies south"), Lang::key("Sheds its fur")},
     Lang::key("A bear eats and eats before winter, storing fat to live on while it sleeps.")},
    {9, Lang::key("How does a wood frog get through a frozen winter?"), {Lang::key("It freezes solid"), Lang::key("It flies south"), Lang::key("It grows fur"), Lang::key("It digs to the sea")},
     Lang::key("Wood frogs can freeze almost solid in winter and thaw out alive in spring.")},
    {9, Lang::key("Which animal hides by looking like a leaf?"), {Lang::key("Leaf insect"), Lang::key("Lion"), Lang::key("Zebra"), Lang::key("Duck")},
     Lang::key("A leaf insect is flat, green and veined, so it looks just like a leaf.")},

    // ---- 10. Food chains and webs ----
    {10, Lang::key("What does a food chain start with?"), {Lang::key("A plant"), Lang::key("A lion"), Lang::key("An eagle"), Lang::key("A shark")},
     Lang::key("Almost every food chain starts with a plant, which makes food from sunlight.")},
    {10, Lang::key("Grass, rabbit, fox: what eats the rabbit?"), {Lang::key("The fox"), Lang::key("The grass"), Lang::key("Nothing"), Lang::key("The sun")},
     Lang::key("In this chain the grass feeds the rabbit, and the rabbit feeds the fox.")},
    {10, Lang::key("Where does a plant get its energy?"), {Lang::key("The Sun"), Lang::key("The soil"), Lang::key("Animals"), Lang::key("The rain")},
     Lang::key("Plants use sunlight to make their own food. That energy passes up the chain.")},
    {10, Lang::key("What is an animal that hunts others called?"), {Lang::key("A predator"), Lang::key("Prey"), Lang::key("A producer"), Lang::key("A herbivore")},
     Lang::key("A predator hunts other animals. An owl is a predator of mice.")},
    {10, Lang::key("What is an animal that is hunted called?"), {Lang::key("Prey"), Lang::key("A predator"), Lang::key("A producer"), Lang::key("A carnivore")},
     Lang::key("Prey animals are hunted for food. A mouse is prey for an owl.")},
    {10, Lang::key("Why are plants called producers?"), {Lang::key("They make food"), Lang::key("They eat animals"), Lang::key("They hunt"), Lang::key("They sleep")},
     Lang::key("Plants produce their own food from sunlight, air and water.")},
    {10, Lang::key("Grass, zebra, lion: which is the producer?"), {Lang::key("Grass"), Lang::key("Zebra"), Lang::key("Lion"), Lang::key("None of these")},
     Lang::key("The grass makes food from sunlight. The zebra and the lion are consumers.")},
    {10, Lang::key("Leaf, caterpillar, bird: which is the prey?"), {Lang::key("Caterpillar"), Lang::key("Leaf"), Lang::key("Bird"), Lang::key("None of these")},
     Lang::key("The bird hunts the caterpillar, so the caterpillar is its prey.")},
    {10, Lang::key("What do decomposers do?"), {Lang::key("Break down the dead"), Lang::key("Hunt at night"), Lang::key("Make sunlight"), Lang::key("Lay eggs")},
     Lang::key("Worms, fungi and tiny bacteria break dead plants and animals down into soil.")},
    {10, Lang::key("Which of these is a decomposer?"), {Lang::key("Earthworm"), Lang::key("Lion"), Lang::key("Grass"), Lang::key("Eagle")},
     Lang::key("Earthworms eat dead leaves and turn them into rich soil.")},
    {10, Lang::key("Grass, mouse, snake, hawk: what is at the top?"), {Lang::key("Hawk"), Lang::key("Snake"), Lang::key("Mouse"), Lang::key("Grass")},
     Lang::key("The hawk eats the snake, and nothing in this chain eats the hawk.")},
    {10, Lang::key("What happens to foxes if the rabbits are gone?"), {Lang::key("Less food for them"), Lang::key("More food for them"), Lang::key("Nothing at all"), Lang::key("They turn to grass")},
     Lang::key("Every link needs the one below it. No rabbits means hungry foxes.")},
    {10, Lang::key("Which of these is a consumer?"), {Lang::key("A rabbit"), Lang::key("Grass"), Lang::key("A tree"), Lang::key("Seaweed")},
     Lang::key("Animals are consumers: they get their food by eating plants or other animals.")},
    {10, Lang::key("Seaweed, fish, seal: what does the seal eat?"), {Lang::key("Fish"), Lang::key("Seaweed"), Lang::key("Nothing"), Lang::key("Sand")},
     Lang::key("Energy goes from the seaweed to the fish, then from the fish to the seal.")},

    {10, Lang::key("What is a food web?"), {Lang::key("Linked food chains"), Lang::key("A spider's web"), Lang::key("A bird's nest"), Lang::key("A fishing net")},
     Lang::key("Most animals eat more than one thing, so food chains join up into a food web.")},
    {10, Lang::key("Why do food chains need the Sun?"), {Lang::key("Plants use its light"), Lang::key("It feeds lions"), Lang::key("It digs the soil"), Lang::key("It makes rain")},
     Lang::key("Without sunlight plants could not make food, and every animal relies on plants.")},
    {10, Lang::key("What would happen to rabbits if foxes vanished?"), {Lang::key("More rabbits"), Lang::key("Fewer rabbits"), Lang::key("Rabbits would fly"), Lang::key("Nothing at all")},
     Lang::key("With no foxes hunting them, there would be more rabbits eating more grass.")},
    {10, Lang::key("What is an animal at the top of a chain called?"), {Lang::key("A top predator"), Lang::key("A producer"), Lang::key("A decomposer"), Lang::key("Prey")},
     Lang::key("A top predator, like an orca, has no animal that hunts it.")},
    {10, Lang::key("What does a scavenger eat?"), {Lang::key("Dead animals"), Lang::key("Only grass"), Lang::key("Sunlight"), Lang::key("Rocks")},
     Lang::key("Scavengers eat animals that have already died, and so they clean up.")},
    {10, Lang::key("Which animal is a scavenger?"), {Lang::key("Vulture"), Lang::key("Cow"), Lang::key("Bee"), Lang::key("Rabbit")},
     Lang::key("Vultures circle high up, looking for dead animals to eat.")},
    {10, Lang::key("Grass, grasshopper, frog, snake: what eats the frog?"), {Lang::key("Snake"), Lang::key("Grass"), Lang::key("Grasshopper"), Lang::key("Nothing")},
     Lang::key("The energy passes from the grass to the grasshopper, to the frog, to the snake.")},
    {10, Lang::key("Plankton, krill, whale: what does the whale eat?"), {Lang::key("Krill"), Lang::key("Seaweed"), Lang::key("Sand"), Lang::key("Rocks")},
     Lang::key("Tiny plankton feed krill, and a blue whale can eat millions of krill in a day.")},
    {10, Lang::key("Why are there fewer lions than zebras?"), {Lang::key("Each lion eats many"), Lang::key("Lions are lazy"), Lang::key("Zebras are faster"), Lang::key("Lions live alone")},
     Lang::key("Energy is lost at every step up a chain, so there is food for only a few hunters.")},
    {10, Lang::key("What turns a dead tree back into soil?"), {Lang::key("Fungi and insects"), Lang::key("Lions"), Lang::key("The Moon"), Lang::key("Birds")},
     Lang::key("Mushrooms, beetles and other decomposers slowly turn dead wood back into soil.")},
    {10, Lang::key("Where is a plant-eater in a food chain?"), {Lang::key("Second, after plants"), Lang::key("First"), Lang::key("At the top"), Lang::key("At the very end")},
     Lang::key("A plant-eater eats the producer at the start of the chain, so it comes second.")},

    // ---- 11. Life cycles ----
    {11, Lang::key("What does a frog lay?"), {Lang::key("Eggs"), Lang::key("Seeds"), Lang::key("Tadpoles"), Lang::key("Froglets")},
     Lang::key("A frog lays jelly-covered eggs, called frogspawn, in water.")},
    {11, Lang::key("What hatches from a frog's egg?"), {Lang::key("A tadpole"), Lang::key("A froglet"), Lang::key("A fish"), Lang::key("A caterpillar")},
     Lang::key("A tadpole hatches from the egg. It lives in water and breathes with gills.")},
    {11, Lang::key("Which legs does a tadpole grow first?"), {Lang::key("Back legs"), Lang::key("Front legs"), Lang::key("All four legs"), Lang::key("None of these")},
     Lang::key("A tadpole grows its back legs first, then its front legs.")},
    {11, Lang::key("What happens to a tadpole's tail?"), {Lang::key("It shrinks away"), Lang::key("It grows longer"), Lang::key("It falls off"), Lang::key("It turns to a leg")},
     Lang::key("As the froglet grows, its body takes the tail back in until it is gone.")},
    {11, Lang::key("What hatches from a butterfly's egg?"), {Lang::key("A caterpillar"), Lang::key("A butterfly"), Lang::key("A tadpole"), Lang::key("A chick")},
     Lang::key("A caterpillar hatches and spends its days eating leaves and growing.")},
    {11, Lang::key("What does a caterpillar change inside?"), {Lang::key("A chrysalis"), Lang::key("A nest"), Lang::key("A web"), Lang::key("An egg")},
     Lang::key("Inside the chrysalis, the caterpillar's body becomes a butterfly.")},
    {11, Lang::key("What comes after the caterpillar?"), {Lang::key("Chrysalis"), Lang::key("Egg"), Lang::key("Butterfly"), Lang::key("Tadpole")},
     Lang::key("Egg, caterpillar, chrysalis, butterfly: the four stages of its life.")},
    {11, Lang::key("What is the big change in a frog's life called?"), {Lang::key("Metamorphosis"), Lang::key("Migration"), Lang::key("Hibernation"), Lang::key("Camouflage")},
     Lang::key("Metamorphosis means a change of shape: tadpole to frog, caterpillar to butterfly.")},
    {11, Lang::key("How long does a hen's egg take to hatch?"), {Lang::key("About 21 days"), Lang::key("About 2 days"), Lang::key("About a year"), Lang::key("About an hour")},
     Lang::key("A hen sits on her eggs for about three weeks to keep them warm.")},
    {11, Lang::key("What does a chick break its egg with?"), {Lang::key("An egg tooth"), Lang::key("Its claws"), Lang::key("Its wings"), Lang::key("Its tail")},
     Lang::key("A chick has a tiny bump on its beak, the egg tooth, to crack the shell.")},
    {11, Lang::key("What does a chick grow into?"), {Lang::key("A hen or rooster"), Lang::key("A duck"), Lang::key("A goose"), Lang::key("A frog")},
     Lang::key("A chick grows into a hen if it is female, or a rooster if it is male.")},
    {11, Lang::key("Where does a chick grow before it hatches?"), {Lang::key("In an egg"), Lang::key("In a pouch"), Lang::key("In water"), Lang::key("In a chrysalis")},
     Lang::key("The chick grows inside the egg, fed by the yolk.")},
    {11, Lang::key("Which of these hatches from an egg?"), {Lang::key("Crocodile"), Lang::key("Cow"), Lang::key("Dog"), Lang::key("Horse")},
     Lang::key("Crocodiles lay eggs in a nest, and the mother guards them.")},
    {11, Lang::key("Which of these is born, not hatched?"), {Lang::key("Puppy"), Lang::key("Chick"), Lang::key("Tadpole"), Lang::key("Duckling")},
     Lang::key("Most mammals, like dogs, give birth to live babies instead of laying eggs.")},
    {11, Lang::key("What is the last stage of a butterfly's life?"), {Lang::key("Butterfly"), Lang::key("Egg"), Lang::key("Caterpillar"), Lang::key("Chrysalis")},
     Lang::key("The butterfly lays eggs, and the cycle starts again.")},
    {11, Lang::key("What does a caterpillar eat?"), {Lang::key("Leaves"), Lang::key("Meat"), Lang::key("Nectar"), Lang::key("Seeds")},
     Lang::key("A caterpillar munches leaves. The butterfly it becomes sips nectar instead.")},

    {11, Lang::key("What does a chick grow before it can fly?"), {Lang::key("Flight feathers"), Lang::key("Fur"), Lang::key("Scales"), Lang::key("Gills")},
     Lang::key("A chick is first covered in fluffy down, then grows the flight feathers it needs.")},
    {11, Lang::key("Where do salmon go to lay their eggs?"), {Lang::key("Up the river"), Lang::key("Into the desert"), Lang::key("Into trees"), Lang::key("Onto ice")},
     Lang::key("Salmon swim back up the river where they hatched to lay their own eggs.")},
    {11, Lang::key("Which baby looks most like its parent?"), {Lang::key("Kitten"), Lang::key("Caterpillar"), Lang::key("Tadpole"), Lang::key("Grub")},
     Lang::key("A kitten looks like a small cat, but a caterpillar looks nothing like a butterfly.")},
    {11, Lang::key("What is a set of eggs laid together called?"), {Lang::key("A clutch"), Lang::key("A school"), Lang::key("A flock"), Lang::key("A herd")},
     Lang::key("A clutch is a set of eggs laid together, like the eggs in one nest.")},
    {11, Lang::key("What does every baby mammal feed on first?"), {Lang::key("Milk"), Lang::key("Seeds"), Lang::key("Insects"), Lang::key("Leaves")},
     Lang::key("Every baby mammal starts life drinking its mother's milk.")},
    {11, Lang::key("What does a newborn joey do first?"), {Lang::key("Climbs to the pouch"), Lang::key("Walks away"), Lang::key("Hatches"), Lang::key("Flies")},
     Lang::key("A newborn joey, smaller than your thumb, crawls up into its mother's pouch.")},
    {11, Lang::key("Where do young mosquitoes live?"), {Lang::key("In water"), Lang::key("In sand"), Lang::key("In trees"), Lang::key("In snow")},
     Lang::key("Mosquitoes lay eggs on water, and the wriggling young live there until they change.")},
    {11, Lang::key("How long is an elephant baby carried before birth?"), {Lang::key("About two years"), Lang::key("About a month"), Lang::key("About a week"), Lang::key("About ten years")},
     Lang::key("An elephant mother carries her baby for about 22 months, longer than any land animal.")},

    // ---- 12. How animals talk ----
    {12, Lang::key("How do bees show each other the way to flowers?"), {Lang::key("They dance"), Lang::key("They sing"), Lang::key("They draw"), Lang::key("They point")},
     Lang::key("A honeybee does a waggle dance that shows the others which way to fly.")},
    {12, Lang::key("Why does a dog wag its tail?"), {Lang::key("To show its mood"), Lang::key("To cool down"), Lang::key("To swat flies"), Lang::key("To swim")},
     Lang::key("A wagging tail shows how a dog feels: often happy, sometimes nervous.")},
    {12, Lang::key("Why do birds sing?"), {Lang::key("To call to others"), Lang::key("To cool down"), Lang::key("To find water"), Lang::key("To grow")},
     Lang::key("Birds sing to find a mate and to tell other birds which patch is theirs.")},
    {12, Lang::key("How do wolves call to their pack?"), {Lang::key("By howling"), Lang::key("By flashing"), Lang::key("By drumming"), Lang::key("By dancing")},
     Lang::key("A wolf's howl carries a long way and helps the pack find each other.")},
    {12, Lang::key("What does a cat's purr usually mean?"), {Lang::key("It is content"), Lang::key("It is hungry"), Lang::key("It is scared"), Lang::key("It is cold")},
     Lang::key("Cats usually purr when they are calm and happy, though some purr when hurt.")},
    {12, Lang::key("How do ants find their way to food?"), {Lang::key("Smell trails"), Lang::key("Maps"), Lang::key("Singing"), Lang::key("Stars")},
     Lang::key("An ant that finds food leaves a scent trail, and the others follow it.")},
    {12, Lang::key("How do fireflies signal to each other?"), {Lang::key("Flashing lights"), Lang::key("Singing"), Lang::key("Dancing"), Lang::key("Hissing")},
     Lang::key("Each kind of firefly has its own pattern of flashes to find a mate.")},
    {12, Lang::key("How do humpback whales talk?"), {Lang::key("With songs"), Lang::key("With lights"), Lang::key("With colors"), Lang::key("They cannot")},
     Lang::key("Humpback whales sing long songs that travel a long way through the ocean.")},
    {12, Lang::key("What does a rattlesnake's rattle say?"), {Lang::key("Stay away"), Lang::key("Come closer"), Lang::key("I am hungry"), Lang::key("Hello")},
     Lang::key("A rattlesnake shakes its rattle to warn bigger animals to keep away.")},
    {12, Lang::key("How do dolphins call each other?"), {Lang::key("Whistles and clicks"), Lang::key("Barking"), Lang::key("Flashing"), Lang::key("Drumming")},
     Lang::key("Each dolphin has its own whistle, a little like a name.")},
    {12, Lang::key("Why does a male frog croak?"), {Lang::key("To call a mate"), Lang::key("To scare fish"), Lang::key("To cool down"), Lang::key("To find food")},
     Lang::key("Male frogs croak to call females to the pond.")},
    {12, Lang::key("Why does a gorilla beat its chest?"), {Lang::key("To show strength"), Lang::key("To clean its fur"), Lang::key("To breathe"), Lang::key("To dance")},
     Lang::key("A male gorilla beats his chest to show others how big and strong he is.")},
    {12, Lang::key("How does a cuttlefish send messages?"), {Lang::key("Changing color"), Lang::key("Singing"), Lang::key("Writing"), Lang::key("Howling")},
     Lang::key("A cuttlefish can ripple waves of color over its skin to signal to others.")},
    {12, Lang::key("What does a skunk do before it sprays?"), {Lang::key("Stamps its feet"), Lang::key("Sings"), Lang::key("Sleeps"), Lang::key("Rolls over")},
     Lang::key("A skunk stamps its feet and raises its tail as a warning first.")},
    {12, Lang::key("Why does a peacock spread its tail?"), {Lang::key("To attract a mate"), Lang::key("To fly"), Lang::key("To keep warm"), Lang::key("To hide")},
     Lang::key("A male peacock fans out his bright tail to impress a peahen.")},
    {12, Lang::key("How do elephants greet each other?"), {Lang::key("Touching trunks"), Lang::key("Shaking hooves"), Lang::key("Barking"), Lang::key("Hissing")},
     Lang::key("Elephants greet each other by touching or twisting their trunks together.")},
    {12, Lang::key("Why do monkeys groom each other?"), {Lang::key("To be friends"), Lang::key("To keep warm"), Lang::key("To cool off"), Lang::key("To hide")},
     Lang::key("Picking through each other's fur keeps monkeys clean and their friendships strong.")},
    {12, Lang::key("What does a goose mean when it hisses?"), {Lang::key("Stay away"), Lang::key("Hello"), Lang::key("Feed me"), Lang::key("I am happy")},
     Lang::key("A hissing goose is warning you to keep away from it or its babies.")},
    {12, Lang::key("What does a lion's roar tell other lions?"), {Lang::key("Keep off my land"), Lang::key("Bring rain"), Lang::key("I am lost"), Lang::key("I am sleepy")},
     Lang::key("A lion's roar can be heard far away and tells other lions whose land it is.")},
    {12, Lang::key("How do prairie dogs warn of danger?"), {Lang::key("Special calls"), Lang::key("Flashing"), Lang::key("Drumming"), Lang::key("Writing")},
     Lang::key("Prairie dogs have different calls for a hawk, a coyote or a person.")},

    // ---- 13. Keeping animals safe ----
    {13, Lang::key("What does endangered mean?"), {Lang::key("Few are left"), Lang::key("Very fast"), Lang::key("Very big"), Lang::key("Very loud")},
     Lang::key("An endangered animal has so few left that it could die out completely.")},
    {13, Lang::key("What does extinct mean?"), {Lang::key("None are left"), Lang::key("Very old"), Lang::key("Asleep"), Lang::key("Hiding")},
     Lang::key("An extinct animal is gone for ever, like the dodo and the dinosaurs.")},
    {13, Lang::key("Which bird is extinct?"), {Lang::key("Dodo"), Lang::key("Pigeon"), Lang::key("Robin"), Lang::key("Crow")},
     Lang::key("The dodo lived on the island of Mauritius and was gone by about 1700.")},
    {13, Lang::key("What is the biggest danger to many animals?"), {Lang::key("Losing their homes"), Lang::key("Too much sun"), Lang::key("Rain"), Lang::key("Night")},
     Lang::key("When forests are cut down or land is built on, animals lose their homes.")},
    {13, Lang::key("How does plastic harm sea animals?"), {Lang::key("They swallow it"), Lang::key("It feeds them"), Lang::key("It keeps them warm"), Lang::key("It helps them swim")},
     Lang::key("Turtles and seabirds can mistake plastic for food or get tangled in it.")},
    {13, Lang::key("How can you help animals?"), {Lang::key("Pick up litter"), Lang::key("Feed them sweets"), Lang::key("Take their eggs"), Lang::key("Chase them")},
     Lang::key("Picking up litter keeps it out of the rivers and seas where animals live.")},
    {13, Lang::key("What is a nature reserve?"), {Lang::key("Protected wild land"), Lang::key("A zoo shop"), Lang::key("A farm"), Lang::key("A city park")},
     Lang::key("A nature reserve is land kept safe so that wild animals and plants can live there.")},
    {13, Lang::key("Which of these is endangered?"), {Lang::key("Tiger"), Lang::key("House cat"), Lang::key("Pigeon"), Lang::key("Rat")},
     Lang::key("Only a few thousand tigers are left in the wild, so they are protected.")},
    {13, Lang::key("Why are bees important to people?"), {Lang::key("They pollinate crops"), Lang::key("They make milk"), Lang::key("They eat pests"), Lang::key("They dig soil")},
     Lang::key("Bees carry pollen from flower to flower, which many fruits and vegetables need.")},
    {13, Lang::key("What can you plant to help bees?"), {Lang::key("Flowers"), Lang::key("Plastic"), Lang::key("Stones"), Lang::key("Nothing")},
     Lang::key("Flowers give bees the nectar and pollen they need.")},
    {13, Lang::key("Which bird came back after being protected?"), {Lang::key("Bald eagle"), Lang::key("Dodo"), Lang::key("Woolly mammoth"), Lang::key("Dinosaur")},
     Lang::key("Bald eagles were once rare, but protecting them helped their numbers grow again.")},
    {13, Lang::key("Why should you leave birds' eggs in the nest?"), {Lang::key("So chicks can hatch"), Lang::key("They are heavy"), Lang::key("They are sticky"), Lang::key("Birds like it")},
     Lang::key("Taking eggs means fewer chicks, and some birds are already rare.")},
    {13, Lang::key("What is poaching?"), {Lang::key("Illegal hunting"), Lang::key("Feeding birds"), Lang::key("Planting trees"), Lang::key("Building nests")},
     Lang::key("Poachers hunt protected animals, like rhinos and elephants, against the law.")},
    {13, Lang::key("Why are there more pandas now?"), {Lang::key("People protect them"), Lang::key("They eat meat now"), Lang::key("They moved to sea"), Lang::key("They lay eggs")},
     Lang::key("Saving bamboo forests and protecting pandas helped their numbers rise.")},
    {13, Lang::key("How can a zoo help endangered animals?"), {Lang::key("Breeds them safely"), Lang::key("Sells them"), Lang::key("Paints them"), Lang::key("Hides them")},
     Lang::key("Some zoos breed rare animals so that they can be returned to the wild.")},
    {13, Lang::key("How does warming hurt polar bears?"), {Lang::key("Sea ice melts"), Lang::key("More snow"), Lang::key("Less sun"), Lang::key("Too many fish")},
     Lang::key("Polar bears hunt seals from the sea ice, which is melting earlier each year.")},
    {13, Lang::key("Why are coral reefs in danger?"), {Lang::key("Seas are warming"), Lang::key("Too many fish"), Lang::key("Too much sand"), Lang::key("The Moon")},
     Lang::key("Water that is too warm makes corals lose their color, and can kill them.")},
    {13, Lang::key("What helps birds in a cold winter?"), {Lang::key("Seeds and water"), Lang::key("Sweets"), Lang::key("Salt"), Lang::key("Bread only")},
     Lang::key("Seeds and fresh water help birds through cold weather when food is scarce.")},
    {13, Lang::key("Why are frogs in danger in many places?"), {Lang::key("Ponds are lost"), Lang::key("Too much rain"), Lang::key("Too many flies"), Lang::key("The Sun")},
     Lang::key("Draining ponds and wetlands takes away the places frogs need to lay eggs.")},
    {13, Lang::key("What can get caught in fishing nets?"), {Lang::key("Dolphins and turtles"), Lang::key("Clouds"), Lang::key("Trees"), Lang::key("Birds' nests")},
     Lang::key("Dolphins and turtles can be caught in nets meant for fish; special nets help them escape.")},

    // ---- 14. Amazing animals ----
    {14, Lang::key("What is the biggest animal ever known?"), {Lang::key("Blue whale"), Lang::key("Elephant"), Lang::key("Dinosaur"), Lang::key("Giraffe")},
     Lang::key("A blue whale is longer than two school buses and heavier than any dinosaur found.")},
    {14, Lang::key("What is the fastest land animal?"), {Lang::key("Cheetah"), Lang::key("Lion"), Lang::key("Horse"), Lang::key("Ostrich")},
     Lang::key("A cheetah can sprint at about 100 km an hour, but only for a short way.")},
    {14, Lang::key("What is the tallest animal?"), {Lang::key("Giraffe"), Lang::key("Elephant"), Lang::key("Ostrich"), Lang::key("Camel")},
     Lang::key("A grown giraffe can stand taller than a double-decker bus.")},
    {14, Lang::key("How many hearts does an octopus have?"), {Lang::key("Three"), Lang::key("One"), Lang::key("Two"), Lang::key("Eight")},
     Lang::key("An octopus has three hearts, and its blood is blue.")},
    {14, Lang::key("Which animal can doze standing up?"), {Lang::key("Horse"), Lang::key("Cat"), Lang::key("Dog"), Lang::key("Snake")},
     Lang::key("A horse can lock its legs, so it can doze standing up without falling.")},
    {14, Lang::key("What is a group of fish called?"), {Lang::key("A school"), Lang::key("A herd"), Lang::key("A flock"), Lang::key("A pack")},
     Lang::key("Fish swimming together are a school. Many eyes spot danger sooner.")},
    {14, Lang::key("What is a group of wolves called?"), {Lang::key("A pack"), Lang::key("A school"), Lang::key("A flock"), Lang::key("A herd")},
     Lang::key("Wolves live and hunt together in a pack, which is usually one family.")},
    {14, Lang::key("Which bird can fly backwards?"), {Lang::key("Hummingbird"), Lang::key("Eagle"), Lang::key("Owl"), Lang::key("Penguin")},
     Lang::key("A hummingbird beats its wings so fast they hum, and it can fly backwards.")},
    {14, Lang::key("How long can a giant tortoise live?"), {Lang::key("Over 100 years"), Lang::key("About 5 years"), Lang::key("About 20 years"), Lang::key("About 1 year")},
     Lang::key("Giant tortoises can live for well over 100 years.")},
    {14, Lang::key("Which is the slowest mammal?"), {Lang::key("Sloth"), Lang::key("Cheetah"), Lang::key("Horse"), Lang::key("Rabbit")},
     Lang::key("A sloth moves so slowly that tiny green plants grow in its fur.")},
    {14, Lang::key("Which animal can grow a new tail?"), {Lang::key("Lizard"), Lang::key("Dog"), Lang::key("Cat"), Lang::key("Horse")},
     Lang::key("Many lizards can drop their tail to escape, then grow a new one.")},
    {14, Lang::key("How does a dolphin find fish in murky water?"), {Lang::key("With echoes"), Lang::key("By smell"), Lang::key("With its fins"), Lang::key("With a light")},
     Lang::key("A dolphin clicks and listens for the echoes, which tell it where fish are.")},
    {14, Lang::key("How many arms does a starfish usually have?"), {Lang::key("Five"), Lang::key("Eight"), Lang::key("Six"), Lang::key("Ten")},
     Lang::key("Most starfish have five arms, and can grow a lost one back.")},
    {14, Lang::key("Which is the biggest bird alive?"), {Lang::key("Ostrich"), Lang::key("Eagle"), Lang::key("Swan"), Lang::key("Penguin")},
     Lang::key("The ostrich is the biggest bird alive, and it lays the biggest eggs.")},
    {14, Lang::key("Which animal rests half its brain at a time?"), {Lang::key("Dolphin"), Lang::key("Cow"), Lang::key("Cat"), Lang::key("Frog")},
     Lang::key("A dolphin rests one half of its brain at a time, so it never forgets to breathe.")},
    {14, Lang::key("What is the smallest bird?"), {Lang::key("Bee hummingbird"), Lang::key("Sparrow"), Lang::key("Robin"), Lang::key("Wren")},
     Lang::key("The bee hummingbird is only about as long as your thumb.")},
    {14, Lang::key("Which mammal can live the longest?"), {Lang::key("Bowhead whale"), Lang::key("Mouse"), Lang::key("Dog"), Lang::key("Horse")},
     Lang::key("A bowhead whale can live for more than 200 years.")},
    {14, Lang::key("How many teeth can a shark grow in its life?"), {Lang::key("Thousands"), Lang::key("Ten"), Lang::key("Twenty"), Lang::key("One")},
     Lang::key("Sharks lose teeth all the time and grow new ones, thousands in a lifetime.")},
    {14, Lang::key("What is a jellyfish mostly made of?"), {Lang::key("Water"), Lang::key("Bone"), Lang::key("Fur"), Lang::key("Feathers")},
     Lang::key("A jellyfish is almost all water and has no brain, heart or bones.")},
    {14, Lang::key("Which animal has fingerprints like ours?"), {Lang::key("Koala"), Lang::key("Snake"), Lang::key("Fish"), Lang::key("Bird")},
     Lang::key("A koala's fingerprints are so like ours that they are hard to tell apart.")},
    {14, Lang::key("Which fish can walk out of water?"), {Lang::key("Mudskipper"), Lang::key("Goldfish"), Lang::key("Shark"), Lang::key("Salmon")},
     Lang::key("A mudskipper breathes air and can hop and climb on mangrove roots at low tide.")},
};

constexpr uint16_t ROW_COUNT = sizeof(ROWS) / sizeof(ROWS[0]);

/* ---- The tables the generated questions are made from. ---- */

enum Group : uint8_t { MAMMAL, BIRD, FISH, REPTILE, AMPHIBIAN, INSECT, GROUP_COUNT };
constexpr uint8_t NONE = 0xFF;

constexpr const char* GROUP_NAMES[GROUP_COUNT] = {Lang::key("Mammal"), Lang::key("Bird"), Lang::key("Fish"), Lang::key("Reptile"),
                                                  Lang::key("Amphibian"), Lang::key("Insect")};
constexpr const char* GROUP_FACTS[GROUP_COUNT] = {
    Lang::key("Mammals have hair or fur and feed their babies milk. Whales and bats are mammals."),
    Lang::key("Birds have feathers and lay eggs. Penguins and ostriches cannot fly, but are birds."),
    Lang::key("Fish live in water and breathe with gills. A shark and a seahorse are both fish."),
    Lang::key("Reptiles have dry, scaly skin. Snakes, lizards, turtles and crocodiles are reptiles."),
    Lang::key("Amphibians start life in water, then most live on land. Frogs and newts are amphibians."),
    Lang::key("Insects have six legs and three body parts. Bees, ants and butterflies are insects."),
};

struct GroupAnimal {
    const char* name;   // as the question says it, article and all: "a whale"
    uint8_t group;
    uint8_t mixup;   // the group players wrongly put it in, offered first; NONE if none
};

constexpr GroupAnimal GROUP_ANIMALS[] = {
    {Lang::key("a whale"), MAMMAL, FISH},        {Lang::key("a dolphin"), MAMMAL, FISH},     {Lang::key("a bat"), MAMMAL, BIRD},
    {Lang::key("a seal"), MAMMAL, FISH},         {Lang::key("a kangaroo"), MAMMAL, NONE},    {Lang::key("an elephant"), MAMMAL, NONE},
    {Lang::key("a mouse"), MAMMAL, NONE},        {Lang::key("a penguin"), BIRD, FISH},       {Lang::key("an ostrich"), BIRD, MAMMAL},
    {Lang::key("an eagle"), BIRD, NONE},          {Lang::key("an owl"), BIRD, NONE},           {Lang::key("a duck"), BIRD, NONE},
    {Lang::key("a shark"), FISH, MAMMAL},        {Lang::key("a seahorse"), FISH, NONE},      {Lang::key("an eel"), FISH, REPTILE},
    {Lang::key("a goldfish"), FISH, NONE},       {Lang::key("a snake"), REPTILE, AMPHIBIAN}, {Lang::key("a crocodile"), REPTILE, AMPHIBIAN},
    {Lang::key("a turtle"), REPTILE, AMPHIBIAN}, {Lang::key("a lizard"), REPTILE, AMPHIBIAN}, {Lang::key("a frog"), AMPHIBIAN, REPTILE},
    {Lang::key("a toad"), AMPHIBIAN, REPTILE},   {Lang::key("a newt"), AMPHIBIAN, REPTILE},  {Lang::key("a salamander"), AMPHIBIAN, REPTILE},
    {Lang::key("a bee"), INSECT, NONE},          {Lang::key("an ant"), INSECT, NONE},         {Lang::key("a butterfly"), INSECT, BIRD},
    {Lang::key("a beetle"), INSECT, NONE},       {Lang::key("a grasshopper"), INSECT, NONE},
};
constexpr uint8_t GROUP_ANIMAL_COUNT = sizeof(GROUP_ANIMALS) / sizeof(GROUP_ANIMALS[0]);

/* Babies' names, each written once. CHICK and the PUP/PUPPY pair are named
 * because the filter in make() has to know them. */
enum Baby : uint8_t {
    CALF, CUB, JOEY, KITTEN, PUPPY, FOAL, LAMB, PIGLET, FAWN, DUCKLING, GOSLING,
    CYGNET, EAGLET, OWLET, TADPOLE, CATERPILLAR, PUP, CHICK, BABY_COUNT
};
constexpr const char* BABY_NAMES[BABY_COUNT] = {
    Lang::key("Calf"), Lang::key("Cub"), Lang::key("Joey"), Lang::key("Kitten"), Lang::key("Puppy"), Lang::key("Foal"), Lang::key("Lamb"), Lang::key("Piglet"), Lang::key("Fawn"),
    Lang::key("Duckling"), Lang::key("Gosling"), Lang::key("Cygnet"), Lang::key("Eaglet"), Lang::key("Owlet"), Lang::key("Tadpole"), Lang::key("Caterpillar"), Lang::key("Pup"), Lang::key("Chick"),
};
/* What is said after a baby question, one sentence per name: something
 * about that baby, not only its name again, so a wrong answer still teaches. */
constexpr const char* BABY_NOTES[BABY_COUNT] = {
    Lang::key("Cows, elephants, whales and giraffes all have babies called calves."),
    Lang::key("Lions, tigers and bears have cubs, which play-fight to learn to hunt."),
    Lang::key("Kangaroos and koalas have joeys, which grow in their mother's pouch."),
    Lang::key("A kitten is born with its eyes shut and opens them after about a week."),
    Lang::key("A puppy is born blind and deaf, and depends on its mother at first."),
    Lang::key("A foal, a baby horse, can stand and walk within hours of being born."),
    Lang::key("A lamb knows its own mother by her bleat, even in a big flock."),
    Lang::key("A mother pig can have ten or more piglets at a time."),
    Lang::key("A fawn's white spots help it hide in the dappled light under trees."),
    Lang::key("Ducklings follow the first thing they see moving, usually their mother."),
    Lang::key("Goslings, baby geese, can swim within a day of hatching."),
    Lang::key("Cygnets, baby swans, are fluffy and grey, and turn white as they grow."),
    Lang::key("An eaglet stays in the nest for about three months before it flies."),
    Lang::key("Owlets hatch covered in soft down and are fed by both parents."),
    Lang::key("A frog's baby is a tadpole, which lives in water and slowly becomes a frog."),
    Lang::key("A butterfly's baby is a caterpillar, which eats and grows, then changes."),
    Lang::key("A seal pup has thick fat to keep it warm on the cold shore or ice."),
    Lang::key("A chick hatches from its egg after about three weeks of being kept warm."),
};
/* Which kind of baby each name is, so the wrong names for a duckling are
 * other birds' babies rather than a calf: 0 mammal, 1 bird, 2 other. */
constexpr uint8_t BABY_KIND[BABY_COUNT] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
                                           1, 1, 1, 2, 2, 0, 1};
static_assert(BABY_KIND[FAWN] == 0 && BABY_KIND[DUCKLING] == 1 && BABY_KIND[OWLET] == 1 &&
                  BABY_KIND[TADPOLE] == 2 && BABY_KIND[PUP] == 0 && BABY_KIND[CHICK] == 1,
              "BABY_KIND has drifted from the Baby enum");

/* `own` is for the languages where this animal's baby has another name than
 * the English one shares out: in most of them only a cow's baby is a calf
 * (Russian has a word for the elephant's, Portuguese has none). It is a key
 * and never a word on the screen: untranslated, the answer is BABY_NAMES'. */
struct BabyAnimal {
    const char* name;   // as the question says it: "cow"
    uint8_t baby;
    const char* own;
};

constexpr BabyAnimal BABY_ANIMALS[] = {
    {Lang::key("cow"), CALF, nullptr},
    {Lang::key("elephant"), CALF, Lang::key("the name of a baby elephant")},
    {Lang::key("whale"), CALF, Lang::key("the name of a baby whale")},
    {Lang::key("giraffe"), CALF, Lang::key("the name of a baby giraffe")},
    {Lang::key("lion"), CUB, Lang::key("the name of a baby lion")},
    {Lang::key("tiger"), CUB, Lang::key("the name of a baby tiger")},
    {Lang::key("bear"), CUB, Lang::key("the name of a baby bear")},
    {Lang::key("kangaroo"), JOEY, Lang::key("the name of a baby kangaroo")},
    {Lang::key("koala"), JOEY, Lang::key("the name of a baby koala")},
    {Lang::key("cat"), KITTEN, nullptr},
    {Lang::key("dog"), PUPPY, nullptr},
    {Lang::key("horse"), FOAL, nullptr},
    {Lang::key("sheep"), LAMB, nullptr},
    {Lang::key("pig"), PIGLET, nullptr},
    {Lang::key("deer"), FAWN, nullptr},
    {Lang::key("duck"), DUCKLING, nullptr},
    {Lang::key("goose"), GOSLING, nullptr},
    {Lang::key("swan"), CYGNET, nullptr},
    {Lang::key("eagle"), EAGLET, nullptr},
    {Lang::key("owl"), OWLET, nullptr},
    {Lang::key("frog"), TADPOLE, nullptr},
    {Lang::key("butterfly"), CATERPILLAR, nullptr},
    {Lang::key("seal"), PUP, nullptr},
    {Lang::key("chicken"), CHICK, nullptr},
};
constexpr uint8_t BABY_ANIMAL_COUNT = sizeof(BABY_ANIMALS) / sizeof(BABY_ANIMALS[0]);

/* What this animal's baby is called, in `tr`'s language. */
inline const char* babyName(const BabyAnimal& a, Lang::Words tr) {
    if (a.own != nullptr) {
        const char* said = tr(a.own);
        if (strcmp(said, a.own) != 0) return said;
    }
    return tr(BABY_NAMES[a.baby]);
}

/* Whether a language has a name for this baby at all. Portuguese calls a baby
 * swan "filhote de cisne", so "What is a baby swan called?" would say its own
 * answer: the animal's name (its last word, past "de la" or "du") stands in
 * the answer as a word. Such an animal is not asked about in that language. */
inline bool babyHasName(const BabyAnimal& a, Lang::Words tr) {
    const char* animal = tr(a.name);
    for (const char* p = animal; *p != '\0'; ++p) {
        if (*p == ' ' || *p == '\'') animal = p + 1;
    }
    const size_t n = strlen(animal);
    const char* said = babyName(a, tr);
    if (n == 0) return true;
    for (const char* p = strstr(said, animal); p != nullptr; p = strstr(p + 1, animal)) {
        if ((p == said || p[-1] == ' ' || p[-1] == '\'') && (p[n] == '\0' || p[n] == ' ')) return false;
    }
    return true;
}

/* The animal question `g` asks about: itself, or in a language with no name
 * for its baby one that has a name, the turns shared out among those. */
inline uint8_t babyAsked(uint8_t g, Lang::Words tr) {
    if (babyHasName(BABY_ANIMALS[g], tr)) return g;
    uint8_t named = 0, before = 0;
    for (uint8_t i = 0; i < BABY_ANIMAL_COUNT; ++i) {
        if (babyHasName(BABY_ANIMALS[i], tr)) ++named;
        else if (i < g) ++before;
    }
    if (named == 0) return g;
    uint8_t want = static_cast<uint8_t>(before % named);
    for (uint8_t i = 0; i < BABY_ANIMAL_COUNT; ++i) {
        if (babyHasName(BABY_ANIMALS[i], tr) && want-- == 0) return i;
    }
    return g;
}

/* Whether `name` may be offered as a WRONG baby name for an animal whose
 * baby is `answer`: never the answer, never "Chick" for a bird (a baby duck
 * is a chick as well as a duckling), never "Pup" for a puppy or the
 * reverse. */
inline bool babyWrongOk(uint8_t answer, uint8_t name) {
    if (name == answer) return false;
    if (BABY_KIND[answer] == 1 && name == CHICK) return false;
    if ((answer == PUPPY && name == PUP) || (answer == PUP && name == PUPPY)) return false;
    return true;
}

enum Diet : uint8_t { PLANTS, ANIMALS, BOTH, DIET_COUNT };

struct DietAnimal {
    const char* name;
    uint8_t diet;
};

/* Only animals whose diet is not in dispute: no dog, no turtle, no bat. */
constexpr DietAnimal DIET_ANIMALS[] = {
    {Lang::key("Cow"), PLANTS},       {Lang::key("Horse"), PLANTS},     {Lang::key("Sheep"), PLANTS},     {Lang::key("Rabbit"), PLANTS},
    {Lang::key("Elephant"), PLANTS},  {Lang::key("Giraffe"), PLANTS},   {Lang::key("Deer"), PLANTS},      {Lang::key("Kangaroo"), PLANTS},
    {Lang::key("Koala"), PLANTS},     {Lang::key("Camel"), PLANTS},
    {Lang::key("Lion"), ANIMALS},     {Lang::key("Tiger"), ANIMALS},    {Lang::key("Cat"), ANIMALS},      {Lang::key("Wolf"), ANIMALS},
    {Lang::key("Shark"), ANIMALS},    {Lang::key("Eagle"), ANIMALS},    {Lang::key("Owl"), ANIMALS},      {Lang::key("Crocodile"), ANIMALS},
    {Lang::key("Snake"), ANIMALS},    {Lang::key("Polar bear"), ANIMALS},
    {Lang::key("Brown bear"), BOTH},  {Lang::key("Pig"), BOTH},         {Lang::key("Chicken"), BOTH},     {Lang::key("Raccoon"), BOTH},
    {Lang::key("Fox"), BOTH},         {Lang::key("Crow"), BOTH},        {Lang::key("Rat"), BOTH},         {Lang::key("Chimpanzee"), BOTH},
};
constexpr uint8_t DIET_ANIMAL_COUNT = sizeof(DIET_ANIMALS) / sizeof(DIET_ANIMALS[0]);

constexpr const char* DIET_QUESTIONS[DIET_COUNT] = {
    Lang::key("Which of these eats only plants?"),
    Lang::key("Which of these eats only other animals?"),
    Lang::key("Which of these eats both plants and animals?"),
};
constexpr const char* DIET_FACTS[DIET_COUNT] = {
    Lang::key("Animals that eat only plants are herbivores, like cows, deer and rabbits."),
    Lang::key("Animals that eat only other animals are carnivores, like lions and sharks."),
    Lang::key("Animals that eat plants and animals are omnivores, like bears and pigs."),
};

/* A wrong answer to a diet question is an animal of a different diet; and
 * for "only plants" or "only other animals" it is the opposite one, never
 * an omnivore, which does eat some of both. */
inline bool dietWrongOk(uint8_t answerDiet, uint8_t otherDiet) {
    if (otherDiet == answerDiet) return false;
    if (answerDiet != BOTH && otherDiet == BOTH) return false;
    return true;
}

enum Home : uint8_t { DESERT, RAINFOREST, OCEAN, POLAR, FARM, HOME_COUNT };

struct HomeAnimal {
    const char* name;
    uint8_t home;
};

constexpr HomeAnimal HOME_ANIMALS[] = {
    {Lang::key("Camel"), DESERT},         {Lang::key("Fennec fox"), DESERT},    {Lang::key("Meerkat"), DESERT},
    {Lang::key("Toucan"), RAINFOREST},    {Lang::key("Sloth"), RAINFOREST},     {Lang::key("Jaguar"), RAINFOREST},
    {Lang::key("Orangutan"), RAINFOREST}, {Lang::key("Poison dart frog"), RAINFOREST},
    {Lang::key("Octopus"), OCEAN},        {Lang::key("Jellyfish"), OCEAN},      {Lang::key("Dolphin"), OCEAN},
    {Lang::key("Shark"), OCEAN},          {Lang::key("Seahorse"), OCEAN},       {Lang::key("Sea turtle"), OCEAN},
    {Lang::key("Polar bear"), POLAR},     {Lang::key("Emperor penguin"), POLAR}, {Lang::key("Walrus"), POLAR},
    {Lang::key("Arctic fox"), POLAR},     {Lang::key("Snowy owl"), POLAR},
    {Lang::key("Cow"), FARM},             {Lang::key("Sheep"), FARM},           {Lang::key("Pig"), FARM},
    {Lang::key("Goat"), FARM},            {Lang::key("Hen"), FARM},             {Lang::key("Horse"), FARM},
};
constexpr uint8_t HOME_ANIMAL_COUNT = sizeof(HOME_ANIMALS) / sizeof(HOME_ANIMALS[0]);

constexpr const char* HOME_QUESTIONS[HOME_COUNT] = {
    Lang::key("Which of these lives in the desert?"),
    Lang::key("Which of these lives in the rainforest?"),
    Lang::key("Which of these lives in the ocean?"),
    Lang::key("Which of these lives near the North or South Pole?"),
    Lang::key("Which of these is a farm animal?"),
};
constexpr const char* HOME_FACTS[HOME_COUNT] = {
    Lang::key("Desert animals can go a long time without water and hide from the midday heat."),
    Lang::key("Rainforests are hot and wet all year, full of trees to climb and hide in."),
    Lang::key("The ocean covers most of the Earth. Its animals swim, float or crawl on the seabed."),
    Lang::key("Polar animals keep warm with thick fur, feathers, or a layer of fat called blubber."),
    Lang::key("Farm animals are looked after by people, who keep them for milk, eggs, wool and more."),
};

/* Two homes stand against each other only when an animal of one could not
 * honestly be said to live in the other: polar animals swim in the sea and
 * whales and sharks swim under polar ice, and camels and goats are both
 * farmed in deserts. */
inline bool homesConflict(uint8_t a, uint8_t b) {
    if (a == b) return true;
    if ((a == OCEAN && b == POLAR) || (a == POLAR && b == OCEAN)) return true;
    if ((a == DESERT && b == FARM) || (a == FARM && b == DESERT)) return true;
    return false;
}

/* Generated questions of a level, after its written rows. */
inline uint8_t generatedCount(uint8_t level) {
    switch (clampLevel(level)) {
        case GROUPS_LEVEL: return GROUP_ANIMAL_COUNT;
        case BABIES_LEVEL: return BABY_ANIMAL_COUNT;
        case DIET_LEVEL: return DIET_ANIMAL_COUNT;
        case HOMES_LEVEL: return HOME_ANIMAL_COUNT;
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

/* Fills options 1..3 with names[] indices other than `answer`: first the
 * ones `prefer` likes, then any `ok` allows, so a question always has the
 * likeliest mistakes when there are enough of them and is never short of
 * options when there are not. `first` (or NONE) is put in option 1. */
template <typename Name, typename Ok, typename Prefer>
inline void fillWrong(Question& q, Name nameOf, uint8_t count, uint8_t answer,
                      uint8_t first, uint32_t& s, Ok ok, Prefer prefer) {
    uint8_t used[4] = {answer, NONE, NONE, NONE};
    uint8_t n = 1;
    if (first != NONE && first != answer && ok(first)) used[n++] = first;
    for (uint8_t pass = 0; pass < 2 && n < 4; ++pass) {
        for (uint8_t tries = 0; tries < 96 && n < 4; ++tries) {
            const uint8_t c = static_cast<uint8_t>(stir(s) % count);
            bool taken = false;
            for (uint8_t k = 0; k < n; ++k) taken = taken || used[k] == c;
            if (taken || !ok(c) || (pass == 0 && !prefer(c))) continue;
            used[n++] = c;
        }
        for (uint8_t c = 0; c < count && n < 4; ++c) {   // never short: scan in order
            bool taken = false;
            for (uint8_t k = 0; k < n; ++k) taken = taken || used[k] == c;
            if (!taken && ok(c) && (pass == 1 || prefer(c))) used[n++] = c;
        }
    }
    for (uint8_t slot = 1; slot < 4; ++slot) {
        snprintf(q.options[slot], OPTION_MAX, "%s", used[slot] == NONE ? "?" : nameOf(used[slot]));
    }
}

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
    const uint8_t gen = generatedCount(level);
    if (gen == 0) {
        make(level, 0, seed, q, tr);
        return;
    }
    const uint8_t g = static_cast<uint8_t>((item - rows) % gen);
    if (level == GROUPS_LEVEL) {
        const GroupAnimal& a = GROUP_ANIMALS[g];
        snprintf(q.text, TEXT_ROOM, tr("What kind of animal is %s?"), tr(a.name));
        snprintf(q.options[0], OPTION_MAX, "%s", GROUP_NAMES[a.group]);
        detail::fillWrong(q, [](uint8_t c) { return GROUP_NAMES[c]; }, GROUP_COUNT, a.group, a.mixup, s,
                          [](uint8_t) { return true; }, [](uint8_t) { return true; });
        snprintf(q.fact, FACT_MAX, "%s", GROUP_FACTS[a.group]);
    } else if (level == BABIES_LEVEL) {
        const BabyAnimal& a = BABY_ANIMALS[babyAsked(g, tr)];
        snprintf(q.text, TEXT_ROOM, tr("What is a baby %s called?"), tr(a.name));
        /* In the language already where it is `own`; tr() leaves that as it is. */
        const char* said = babyName(a, tr);
        const bool shared = strcmp(said, tr(BABY_NAMES[a.baby])) == 0;
        snprintf(q.options[0], OPTION_MAX, "%s", shared ? BABY_NAMES[a.baby] : said);
        const uint8_t ans = a.baby;
        detail::fillWrong(q, [](uint8_t c) { return BABY_NAMES[c]; }, BABY_COUNT, ans, NONE, s,
                          [ans, said, tr](uint8_t c) {
                              return babyWrongOk(ans, c) && strcmp(tr(BABY_NAMES[c]), said) != 0;
                          },
                          [ans](uint8_t c) { return BABY_KIND[c] == BABY_KIND[ans]; });
        snprintf(q.fact, FACT_MAX, "%s", BABY_NOTES[ans]);
    } else if (level == DIET_LEVEL) {
        const DietAnimal& a = DIET_ANIMALS[g];
        snprintf(q.text, TEXT_ROOM, "%s", tr(DIET_QUESTIONS[a.diet]));
        snprintf(q.options[0], OPTION_MAX, "%s", a.name);
        const uint8_t diet = a.diet;
        detail::fillWrong(q, [](uint8_t c) { return DIET_ANIMALS[c].name; }, DIET_ANIMAL_COUNT, g, NONE, s,
                          [diet](uint8_t c) { return dietWrongOk(diet, DIET_ANIMALS[c].diet); },
                          [](uint8_t) { return true; });
        snprintf(q.fact, FACT_MAX, "%s", DIET_FACTS[a.diet]);
    } else {   // HOMES_LEVEL
        const HomeAnimal& a = HOME_ANIMALS[g];
        snprintf(q.text, TEXT_ROOM, "%s", tr(HOME_QUESTIONS[a.home]));
        snprintf(q.options[0], OPTION_MAX, "%s", a.name);
        const uint8_t home = a.home;
        detail::fillWrong(q, [](uint8_t c) { return HOME_ANIMALS[c].name; }, HOME_ANIMAL_COUNT, g, NONE, s,
                          [home](uint8_t c) { return !homesConflict(home, HOME_ANIMALS[c].home); },
                          [](uint8_t) { return true; });
        snprintf(q.fact, FACT_MAX, "%s", HOME_FACTS[a.home]);
    }
}

}  // namespace AnimalsCourse
