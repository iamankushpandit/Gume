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

constexpr Level LEVELS[LEVEL_COUNT] = {
    {"Animal groups"},       {"Babies and parents"},   {"Body parts"},
    {"What makes a group"},  {"Moving and breathing"}, {"What animals eat"},
    {"Senses"},              {"Homes and habitats"},   {"Fitting in"},
    {"Food chains and webs"}, {"Life cycles"},         {"How animals talk"},
    {"Keeping animals safe"}, {"Amazing animals"},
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

constexpr uint8_t LEVEL_LINE_MAX = 30;
inline int levelLine(uint8_t level, char* out, size_t len) {
    return snprintf(out, len, "Level %u: %s", static_cast<unsigned>(clampLevel(level)),
                    levelName(level));
}

/* One written question. options[0] is the answer. */
struct Row {
    uint8_t level;
    const char* question;
    const char* options[4];
    const char* fact;
};

constexpr Row ROWS[] = {
    // ---- 1. Animal groups (and one question per animal in GROUP_ANIMALS) ----
    {1, "Which of these is a mammal?", {"Whale", "Shark", "Salmon", "Octopus"},
     "A whale breathes air and feeds its baby milk, so it is a mammal, not a fish."},
    {1, "Which of these is a bird?", {"Penguin", "Bat", "Butterfly", "Bee"},
     "A penguin cannot fly, but it has feathers, so it is a bird. A bat is a mammal."},
    {1, "Which of these is an insect?", {"Ant", "Spider", "Snail", "Worm"},
     "An ant has six legs. A spider has eight, so it is not an insect."},
    {1, "Which of these is a reptile?", {"Snake", "Frog", "Worm", "Eel"},
     "A snake has dry scales. A frog has smooth, damp skin: it is an amphibian."},
    {1, "Which of these is a fish?", {"Seahorse", "Dolphin", "Whale", "Seal"},
     "A seahorse is a small fish that swims upright and breathes with gills."},
    {1, "Which of these is an amphibian?", {"Frog", "Lizard", "Turtle", "Snake"},
     "Frogs begin life in water as tadpoles. Lizards, turtles and snakes are reptiles."},

    // ---- 2. Babies and parents (and one question per animal in BABY_ANIMALS) ----
    {2, "What is a baby fish called?", {"Fry", "Cub", "Lamb", "Joey"},
     "Baby fish are called fry. Many fish lay hundreds of eggs at once."},
    {2, "Where does a baby kangaroo grow?", {"In a pouch", "In a nest", "In an egg", "In a den"},
     "A joey is born as small as a jelly bean and grows in its mother's pouch."},
    {2, "Which baby drinks its mother's milk?", {"A calf", "A chick", "A tadpole", "A duckling"},
     "Mammals feed their babies milk. Chicks, tadpoles and ducklings do not."},
    {2, "What are puppies born together called?", {"A litter", "A flock", "A herd", "A school"},
     "Puppies or kittens born to one mother at the same time are a litter."},

    {2, "Which father keeps the egg warm all winter?", {"Emperor penguin", "Hen", "Duck", "Owl"},
     "An emperor penguin father holds the egg on his feet, under a warm flap of skin, for two months."},
    {2, "Which father carries the babies in a pouch?", {"Seahorse", "Kangaroo", "Koala", "Frog"},
     "A male seahorse carries the eggs in his pouch until the babies swim out."},
    {2, "How does a mother cat carry a kitten?", {"By the scruff", "On her back", "In a pouch", "In her paws"},
     "She gently holds the loose skin on the back of its neck, and the kitten goes still."},
    {2, "What do baby birds eat in the nest?", {"Food from parents", "Milk", "Grass they find", "Nothing"},
     "Parent birds bring food to the nest many times a day until the chicks can fly."},
    {2, "Which baby rides on its mother's back?", {"Koala joey", "Calf", "Duckling", "Tadpole"},
     "An older koala joey leaves the pouch and rides around on its mother's back."},
    {2, "Which mother lays her eggs and leaves them?", {"Sea turtle", "Penguin", "Hen", "Swan"},
     "A sea turtle buries her eggs in the sand, and the babies find the sea on their own."},

    // ---- 3. Body parts ----
    {3, "What do fish use to breathe under water?", {"Gills", "Lungs", "Fins", "Scales"},
     "Gills take oxygen out of the water as it flows over them."},
    {3, "What do fish use to swim and steer?", {"Fins", "Gills", "Feathers", "Claws"},
     "A fish's tail fin pushes it along, and its other fins steer and balance."},
    {3, "What covers a bird's body?", {"Feathers", "Fur", "Scales", "A shell"},
     "Feathers keep a bird warm and dry and help it fly. Only birds have them."},
    {3, "What covers a snake's body?", {"Scales", "Feathers", "Fur", "Slime"},
     "Dry scales protect a snake's skin. It sheds its old skin as it grows."},
    {3, "What keeps a bear warm in winter?", {"Thick fur", "Feathers", "Scales", "Gills"},
     "Thick fur traps warm air next to the bear's skin."},
    {3, "What does a bird use to fly?", {"Wings", "Fins", "Gills", "Its beak"},
     "Birds flap their wings to fly. Bats and many insects have wings too."},
    {3, "What does an elephant use to drink?", {"Its trunk", "Its tusks", "Its ears", "Its tail"},
     "An elephant sucks water up its trunk, then squirts it into its mouth."},
    {3, "What does a turtle carry on its back?", {"A shell", "A pouch", "A fin", "A nest"},
     "A turtle's shell is part of its skeleton, so it can never climb out of it."},
    {3, "What does a bird use to pick up food?", {"Its beak", "Its wings", "Its tail", "Its feathers"},
     "Beaks come in many shapes: a hooked beak tears meat, a long thin one sips."},
    {3, "What does a cat use its whiskers for?", {"Feeling its way", "Eating", "Hearing", "Swimming"},
     "Whiskers feel tiny movements in the air, so a cat can sense what is near."},
    {3, "What does an insect use its feelers for?", {"Touch and smell", "Flying", "Eating", "Walking"},
     "Feelers, or antennae, help an insect touch, smell and find its way."},
    {3, "What helps a duck to swim?", {"Webbed feet", "Long claws", "A trunk", "Gills"},
     "Skin between a duck's toes pushes on the water like a paddle."},
    {3, "What is stored in a camel's hump?", {"Fat", "Water", "Milk", "Air"},
     "A camel's hump stores fat, not water: food for long trips across the desert."},
    {3, "Why does a giraffe have a long neck?", {"To reach high leaves", "To swim", "To dig", "To keep warm"},
     "A long neck lets a giraffe eat the leaves at the tops of trees."},
    {3, "What does an eagle grab its food with?", {"Talons", "Its beak", "Its wings", "Feathers"},
     "Talons are an eagle's sharp, hooked claws, strong enough to grip a fish."},
    {3, "What does a hedgehog have on its back?", {"Spines", "Feathers", "Scales", "A shell"},
     "A hedgehog's spines are stiff hairs. Rolled in a ball, they point every way."},

    {3, "What does a rhino use its horn for?", {"Defending itself", "Hearing", "Breathing", "Swimming"},
     "A rhino's horn is made of keratin, like your fingernails, and keeps danger away."},
    {3, "What are an elephant's tusks?", {"Long teeth", "Horns", "Bones of the nose", "Claws"},
     "Tusks are giant front teeth that keep growing. Elephants use them to dig and lift."},
    {3, "What does a woodpecker use its beak for?", {"Drilling into wood", "Swimming", "Digging sand", "Catching fish"},
     "A woodpecker drills into trees to find insects and to make a hole for its nest."},
    {3, "What does a frog use its long tongue for?", {"Catching insects", "Breathing", "Smelling", "Swimming"},
     "A frog's sticky tongue flicks out and snaps an insect back in the blink of an eye."},
    {3, "What does a kangaroo use its big tail for?", {"Balance", "Swimming", "Flying", "Digging"},
     "A kangaroo leans on its strong tail to balance, and can even stand on it."},
    {3, "What does a spider monkey use its tail for?", {"Holding branches", "Swimming", "Digging", "Hearing"},
     "A spider monkey's tail can grip a branch like an extra hand."},
    {3, "What does a crab use its claws for?", {"Grabbing food", "Breathing", "Swimming", "Seeing"},
     "A crab's claws pinch, crush and carry food, and scare off enemies."},
    {3, "What does a beaver use its big front teeth for?", {"Cutting down trees", "Catching fish", "Digging sand", "Drinking"},
     "A beaver's front teeth never stop growing, so gnawing wood keeps them short."},
    {3, "What does a pelican's pouch hold?", {"Fish and water", "Eggs", "Babies", "Air"},
     "A pelican scoops up fish in the pouch under its beak, then lets the water drain out."},
    {3, "What are a fish's scales for?", {"Protection", "Flying", "Hearing", "Making milk"},
     "Scales overlap like the tiles on a roof and protect the fish's body."},

    // ---- 4. What makes a group ----
    {4, "Which animals have feathers?", {"Birds", "Fish", "Reptiles", "Mammals"},
     "Every bird has feathers, and no other animal alive today does."},
    {4, "Which animals feed their babies milk?", {"Mammals", "Birds", "Reptiles", "Insects"},
     "Mammals feed their babies milk, and they have hair or fur."},
    {4, "How many legs does an insect have?", {"Six", "Eight", "Four", "Ten"},
     "Every insect has six legs and a body in three parts."},
    {4, "How many legs does a spider have?", {"Eight", "Six", "Four", "Ten"},
     "A spider has eight legs, so it is not an insect. It is an arachnid."},
    {4, "How many body parts does an insect have?", {"Three", "Two", "Four", "Six"},
     "An insect's body has three parts: a head, a thorax and an abdomen."},
    {4, "Which animals breathe with gills all their lives?", {"Fish", "Mammals", "Birds", "Reptiles"},
     "Fish keep their gills for life. Tadpoles have gills too, then lose them."},
    {4, "Which animals have dry, scaly skin?", {"Reptiles", "Amphibians", "Mammals", "Fish"},
     "Reptiles have dry scales. Amphibians have smooth, damp skin."},
    {4, "Which animals start in water, then breathe air?", {"Amphibians", "Fish", "Birds", "Mammals"},
     "Amphibians hatch in water with gills, then grow lungs. Amphibian means both lives."},
    {4, "Which mammal can fly?", {"Bat", "Eagle", "Moth", "Penguin"},
     "Bats are the only mammals that truly fly. Their wings are made of skin."},
    {4, "Which mammal lays eggs?", {"Platypus", "Kangaroo", "Dolphin", "Bat"},
     "The platypus and the echidna are the only mammals that lay eggs."},
    {4, "Which bird cannot fly?", {"Ostrich", "Eagle", "Owl", "Robin"},
     "An ostrich is too heavy to fly, but it runs faster than any other bird."},
    {4, "What do all birds lay?", {"Eggs", "Seeds", "Tadpoles", "Pups"},
     "All birds lay eggs with hard shells, and most keep them warm in a nest."},
    {4, "Which of these has a backbone?", {"Frog", "Worm", "Jellyfish", "Snail"},
     "Fish, amphibians, reptiles, birds and mammals have backbones. Worms do not."},
    {4, "Which animals keep warm inside, in any weather?", {"Birds and mammals", "Fish and frogs", "Snakes and lizards", "Insects"},
     "Birds and mammals make their own heat, so their bodies stay warm in the cold."},
    {4, "Why does a lizard lie in the sun?", {"To warm up", "To sleep", "To hide", "To find water"},
     "Reptiles cannot make their own heat, so they warm up in the sun."},

    {4, "Why is a whale a mammal, not a fish?", {"It breathes air", "It swims", "It is big", "It has fins"},
     "Whales breathe air through a blowhole and feed their babies milk, like all mammals."},
    {4, "Why is a penguin a bird?", {"It has feathers", "It swims", "It eats fish", "Black and white"},
     "Penguins cannot fly, but they have feathers and lay eggs, so they are birds."},
    {4, "Why is a bat a mammal, not a bird?", {"It has fur", "It can fly", "It has wings", "It eats insects"},
     "Bats have fur and feed their babies milk. Birds have feathers instead."},
    {4, "What is unusual about a platypus?", {"It lays eggs", "It has gills", "It has feathers", "It cannot swim"},
     "The platypus is a mammal with fur that feeds its babies milk, yet it lays eggs."},
    {4, "Why is a shark a fish?", {"It has gills", "It is big", "It has teeth", "It swims fast"},
     "A shark breathes with gills all its life, so it is a fish, not a mammal."},
    {4, "Which group has smooth, damp skin?", {"Amphibians", "Reptiles", "Birds", "Insects"},
     "Amphibians like frogs keep their skin damp, and can even breathe through it."},
    {4, "Which animals wear their skeleton outside?", {"Insects", "Mammals", "Birds", "Fish"},
     "An insect's hard outer skeleton covers it like a suit of armour."},
    {4, "Which group lays eggs with leathery shells?", {"Reptiles", "Mammals", "Birds", "Fish"},
     "Most reptiles lay soft, leathery eggs, often buried in sand or soil. Birds' are hard."},
    {4, "Which of these has no backbone?", {"Insect", "Bird", "Fish", "Mammal"},
     "Animals with no backbone, like insects, worms and snails, are called invertebrates."},
    {4, "Is a spider an insect?", {"No, it has 8 legs", "Yes", "Only some", "Only the babies"},
     "Spiders have eight legs and two body parts. Insects have six legs and three."},

    // ---- 5. Moving and breathing ----
    {5, "How does a snake move without legs?", {"By wriggling", "By hopping", "By flying", "By rolling"},
     "A snake pushes its belly scales against the ground and wriggles along in waves."},
    {5, "How does a kangaroo get about?", {"By hopping", "By crawling", "By swimming", "By flying"},
     "A kangaroo hops on its big back legs, using its tail to balance."},
    {5, "How does a fish push through water?", {"Swinging its tail", "Flapping wings", "Walking", "Hopping"},
     "A fish swings its tail from side to side to push itself through the water."},
    {5, "What makes a bird's wings flap?", {"Chest muscles", "Its beak", "Its feet", "The wind"},
     "Strong chest muscles flap a bird's wings, and light bones help it lift off."},
    {5, "Why are a bird's bones so light?", {"They are hollow", "They are small", "They are soft", "They are wet"},
     "Many bird bones are hollow inside, with thin struts that keep them strong."},
    {5, "How does an octopus move fast?", {"Squirting water", "Running", "Flying", "Rolling"},
     "An octopus shoots water out of a tube, which pushes it the other way like a jet."},
    {5, "Which animal swings through trees by its arms?", {"Gibbon", "Cow", "Penguin", "Snail"},
     "A gibbon swings from branch to branch on its long arms."},
    {5, "How does a snail move?", {"On one foot", "On six legs", "By hopping", "By flying"},
     "A snail glides along on one big, muscly foot, over a trail of slime."},
    {5, "Which animal glides but cannot truly fly?", {"Flying squirrel", "Bat", "Eagle", "Bee"},
     "A flying squirrel spreads flaps of skin between its legs to glide from tree to tree."},
    {5, "How does a penguin swim?", {"Flapping flippers", "Kicking only", "Wriggling", "Walking"},
     "A penguin's wings are stiff flippers, so it flies through the water instead of the air."},
    {5, "What keeps a duck afloat and dry?", {"Oily feathers", "Heavy bones", "Big ears", "A long tail"},
     "A duck's oily feathers keep water out and trap air, so it floats."},
    {5, "Why does a dolphin come up to the surface?", {"To breathe air", "To eat grass", "To lay eggs", "To sleep on land"},
     "A dolphin is a mammal, so it must come up to breathe through its blowhole."},
    {5, "What do fish take from water to breathe?", {"Oxygen", "Salt", "Sand", "Light"},
     "Water holds oxygen. A fish's gills take it out as the water flows through them."},
    {5, "What do mammals breathe with?", {"Lungs", "Gills", "Feathers", "Scales"},
     "Mammals, birds and reptiles all breathe air into lungs."},
    {5, "Where is a whale's nose?", {"On top of its head", "At its tail", "Under its fin", "It has none"},
     "A whale's nose is a blowhole on top of its head, so it can breathe at the surface."},
    {5, "How does an insect breathe?", {"Through tiny holes", "With gills", "With a nose", "It does not"},
     "Insects breathe through tiny holes along their sides, called spiracles."},
    {5, "How can a frog breathe under water?", {"Through its skin", "With gills", "With a snorkel", "It cannot"},
     "A frog's thin, damp skin lets oxygen in, so it can stay under water for a while."},
    {5, "How does a tadpole breathe?", {"With gills", "With lungs", "Through its nose", "It does not"},
     "A tadpole breathes with gills, like a fish, until it grows lungs."},
    {5, "How long can a sperm whale hold its breath?", {"Over an hour", "A minute", "Ten seconds", "A whole day"},
     "Sperm whales dive deep for food and can stay under for more than an hour."},
    {5, "Which animal can walk upside down on a ceiling?", {"Gecko", "Cow", "Horse", "Penguin"},
     "Millions of tiny hairs on a gecko's toes cling to almost any surface."},
    {5, "Which bird is fastest in a dive?", {"Peregrine falcon", "Ostrich", "Penguin", "Chicken"},
     "A peregrine falcon dives at over 300 km an hour, faster than any other animal."},
    {5, "What helps a shark stay up in the water?", {"An oily liver", "Air bubbles", "Light feathers", "Big ears"},
     "A shark's big, oily liver is lighter than water, and swimming keeps it up too."},
    {5, "How does an earthworm move?", {"Stretch and squeeze", "Hopping", "Flying", "On legs"},
     "An earthworm stretches its front forward, then pulls its back end up behind it."},
    {5, "How does a frog jump so far?", {"Long back legs", "Big ears", "A long tail", "Strong wings"},
     "A frog's long, strong back legs push it many times its own length."},

    // ---- 6. What animals eat (and one question per animal in DIET_ANIMALS) ----
    {6, "What is an animal that eats only plants?", {"A herbivore", "A carnivore", "An omnivore", "A predator"},
     "Herbivores eat plants: grass, leaves, fruit or seeds."},
    {6, "What is an animal that eats only meat?", {"A carnivore", "A herbivore", "An omnivore", "A producer"},
     "A carnivore eats other animals. Its sharp teeth are made for tearing meat."},
    {6, "What eats both plants and meat?", {"An omnivore", "A herbivore", "A carnivore", "A producer"},
     "Omnivores eat both: a bear eats berries and fish."},
    {6, "What are a cow's flat back teeth for?", {"Grinding plants", "Tearing meat", "Cracking shells", "Catching fish"},
     "Flat teeth grind tough grass. Sharp teeth, like a lion's, tear meat."},
    {6, "What does a giant panda eat most?", {"Bamboo", "Fish", "Honey", "Meat"},
     "A giant panda eats bamboo for over ten hours a day."},
    {6, "What does a koala eat?", {"Eucalyptus leaves", "Fish", "Insects", "Bamboo"},
     "Koalas eat almost nothing but eucalyptus leaves, and sleep most of the day."},
    {6, "What do bees collect from flowers?", {"Nectar and pollen", "Seeds", "Water", "Leaves"},
     "Bees make honey from nectar and feed pollen to their young."},

    // ---- 7. Senses ----
    {7, "Which sense does a dog use most?", {"Smell", "Taste", "Sight", "Touch"},
     "A dog's nose is far better than ours: it can follow a smell for a long way."},
    {7, "How does a bat find its way in the dark?", {"With echoes", "With a light", "By taste", "By touch"},
     "A bat squeaks and listens for the echoes that bounce back off things around it."},
    {7, "What helps an owl hunt in the dark?", {"Sharp hearing", "A long tail", "Bright colors", "Sharp teeth"},
     "An owl's flat face funnels sound to its ears, so it can hear a mouse under snow."},
    {7, "What does a snake smell with?", {"Its tongue", "Its ears", "Its tail", "Its scales"},
     "A snake flicks its tongue to collect smells and carries them into its mouth."},
    {7, "Why are a rabbit's eyes on the sides of its head?", {"To see danger", "To see colors", "To sleep", "To smell"},
     "Eyes on the sides let a rabbit see almost all the way round and spot danger."},
    {7, "Why do hunters often have eyes at the front?", {"To judge distance", "To see behind", "To sleep", "To look kind"},
     "Two eyes facing forward help a hunter tell exactly how far away its prey is."},
    {7, "What does a butterfly taste with?", {"Its feet", "Its wings", "Its eyes", "Its tail"},
     "A butterfly tastes with its feet, so it knows a leaf is right as soon as it lands."},
    {7, "What can a shark smell from far away?", {"A drop of blood", "Music", "Colors", "Clouds"},
     "Sharks can smell a tiny amount of blood in the water from a long way off."},
    {7, "How does a mole find worms underground?", {"Touch and smell", "Sharp eyes", "Echoes", "A light"},
     "Moles can hardly see, so they find worms by touch and smell."},
    {7, "What can a bee see that we cannot?", {"Ultraviolet light", "Sound", "Wind", "Smells"},
     "Bees see ultraviolet light, which shows patterns on flowers that point to the nectar."},
    {7, "What can an elephant feel through its feet?", {"Rumbles far away", "Rain on its back", "Its heartbeat", "Music"},
     "Elephants can feel deep rumbles in the ground made by other elephants far off."},
    {7, "Which bird can see well at night?", {"Owl", "Chicken", "Pigeon", "Robin"},
     "An owl's huge eyes gather what little light there is, so it can see at night."},
    {7, "Why does a dog sniff the ground?", {"To read smells", "To eat dirt", "To sleep", "To hear"},
     "Smells on the ground tell a dog who passed by, and where they went."},
    {7, "What can a pit viper sense in the dark?", {"Body heat", "Colors", "Music", "Wind"},
     "Pits on a viper's face sense warmth, so it can find a warm mouse in the dark."},
    {7, "What can an eagle see from high up?", {"A rabbit far below", "Only clouds", "Nothing at all", "Only the sun"},
     "An eagle sees far more sharply than we do, so it spots prey from high in the sky."},
    {7, "How does a fish feel movement in water?", {"A line on each side", "Its teeth", "Its fins", "Its tail"},
     "A line of tiny sensors along each side of a fish feels movement in the water."},
    {7, "Which animal has the biggest eyes?", {"Giant squid", "Elephant", "Whale shark", "Owl"},
     "A giant squid's eyes can be as big as a dinner plate."},
    {7, "How many eyes does a spider usually have?", {"Eight", "Two", "Four", "Six"},
     "Most spiders have eight eyes, though many of them still do not see very well."},
    {7, "How does a cat listen hard?", {"Turns its ears", "Folds its ears", "Shuts its eyes", "Sniffs"},
     "A cat can turn each ear on its own, to catch sounds from every direction."},
    {7, "What helps a catfish find food in mud?", {"Its whiskers", "Its scales", "Its tail", "Its fins"},
     "A catfish's whiskers, called barbels, can taste and feel in murky water."},

    // ---- 8. Homes and habitats (and one question per animal in HOME_ANIMALS) ----
    {8, "What is an animal's habitat?", {"Where it lives", "What it eats", "Its baby", "Its name"},
     "A habitat is an animal's home, with the food, water and shelter it needs."},
    {8, "Which home is the driest?", {"Desert", "Rainforest", "Ocean", "Pond"},
     "Deserts get very little rain. Some are hot by day and cold at night."},
    {8, "Which home is warm and wet all year?", {"Rainforest", "Desert", "Polar ice", "Mountain top"},
     "Rainforests get rain most days and hold more kinds of animal than anywhere on land."},
    {8, "Where does a beaver build its home?", {"In a river", "In a tree", "In the sand", "On a farm"},
     "A beaver builds a lodge of sticks and mud in the water."},

    // ---- 9. Fitting in: staying safe, warm and cool ----
    {9, "What is sleeping through the winter called?", {"Hibernation", "Migration", "Camouflage", "Hatching"},
     "A hibernating animal slows right down and lives on the fat it stored up."},
    {9, "What is a long journey made every year called?", {"Migration", "Hibernation", "Camouflage", "Hatching"},
     "Many birds migrate to warmer places for the winter and come back in spring."},
    {9, "What is it called when an animal blends in?", {"Camouflage", "Migration", "Hibernation", "Hatching"},
     "Camouflage hides an animal by making it look like the things around it."},
    {9, "Why is a polar bear's fur white?", {"To hide in snow", "To keep cool", "To look clean", "To scare others"},
     "White fur blends in with snow and ice, so seals do not see the bear coming."},
    {9, "Which animal can change the color of its skin?", {"Chameleon", "Cow", "Elephant", "Horse"},
     "A chameleon changes color to show its mood, to warm up or cool down, and to hide."},
    {9, "Which animal hibernates?", {"Hedgehog", "Cow", "Horse", "Penguin"},
     "A hedgehog curls up in a nest of leaves and sleeps through the winter."},
    {9, "Which bird migrates the furthest?", {"Arctic tern", "Chicken", "Ostrich", "Penguin"},
     "Arctic terns fly from the Arctic to the Antarctic and back every year."},
    {9, "How does a camel keep sand out of its eyes?", {"Long eyelashes", "Webbed feet", "Gills", "Feathers"},
     "Long eyelashes, and nostrils it can close, keep blowing sand out."},
    {9, "What keeps a whale warm in icy water?", {"Blubber", "Feathers", "Scales", "Gills"},
     "Blubber is a thick layer of fat under the skin that holds in heat."},
    {9, "How does a skunk keep enemies away?", {"A bad smell", "Sharp teeth", "A loud roar", "Running fast"},
     "A skunk sprays a smell so strong that most enemies leave it alone."},
    {9, "How does a hedgehog protect itself?", {"Rolls into a ball", "Changes color", "Flies away", "Swims away"},
     "A hedgehog rolls into a ball, and its spines point out all round."},
    {9, "What is an animal that is awake at night called?", {"Nocturnal", "Herbivore", "Migrating", "Hibernating"},
     "Owls, bats and hedgehogs are nocturnal: they sleep by day and wake at night."},
    {9, "Why do geese fly in a V shape?", {"To save energy", "To look nice", "To keep warm", "To find food"},
     "Each goose rides on air stirred up by the one in front, which saves effort."},
    {9, "How does a stick insect hide?", {"It looks like a twig", "It digs a hole", "It swims away", "It changes color"},
     "A stick insect is long, thin and brown, so birds take it for a twig."},
    {9, "Why does a fennec fox have big ears?", {"To lose heat", "To fly", "To dig", "To swim"},
     "Its huge ears let heat out to keep it cool, and hear prey under the sand."},
    {9, "Which animal stores food for winter?", {"Squirrel", "Cow", "Shark", "Butterfly"},
     "Squirrels bury nuts before winter and dig them up when food is hard to find."},

    {9, "How does a dog cool down?", {"Panting", "Sweating fur", "Shivering", "Growling"},
     "A dog pants with its tongue out, and the wet air carries heat away."},
    {9, "How does an elephant cool off?", {"Flapping its ears", "Growing fur", "Shivering", "Hibernating"},
     "Blood cools as it flows through an elephant's big, thin ears when they flap."},
    {9, "Why do emperor penguins huddle together?", {"To keep warm", "To hide", "To sleep", "To fight"},
     "Emperor penguins huddle in big groups and take turns in the warm middle."},
    {9, "How do many desert animals avoid the heat?", {"Come out at night", "Grow thick fur", "Lie in the sun", "Swim"},
     "Many desert animals hide in burrows by day and come out in the cool of the night."},
    {9, "Why do many birds fly far away for winter?", {"To find food", "To find snow", "To sleep", "To lose weight"},
     "In winter insects and seeds are hard to find, so many birds fly to warmer places."},
    {9, "How does a lizard cool down?", {"Moves into shade", "Grows fur", "Takes off its scales", "Flaps its ears"},
     "A lizard makes no heat of its own, so it moves between sun and shade."},
    {9, "What happens to an arctic fox's fur in winter?", {"It turns white", "It falls out", "It turns red", "It gets shorter"},
     "An arctic fox's coat turns white in winter and brown in summer, to match the ground."},
    {9, "Why do humpback whales swim to warm seas?", {"To have their calves", "To find ice", "To hibernate", "To lay eggs"},
     "Humpbacks feed in cold seas, then swim to warm water to have their babies."},
    {9, "Which animal's stripes hide it in tall grass?", {"Tiger", "Flamingo", "Polar bear", "Parrot"},
     "A tiger's stripes break up its shape among the shadows of tall grass."},
    {9, "What does a bear do before its winter sleep?", {"Eats a lot", "Builds a boat", "Flies south", "Sheds its fur"},
     "A bear eats and eats before winter, storing fat to live on while it sleeps."},
    {9, "How does a wood frog get through a frozen winter?", {"It freezes solid", "It flies south", "It grows fur", "It digs to the sea"},
     "Wood frogs can freeze almost solid in winter and thaw out alive in spring."},
    {9, "Which animal hides by looking like a leaf?", {"Leaf insect", "Lion", "Zebra", "Duck"},
     "A leaf insect is flat, green and veined, so it looks just like a leaf."},

    // ---- 10. Food chains and webs ----
    {10, "What does a food chain start with?", {"A plant", "A lion", "An eagle", "A shark"},
     "Almost every food chain starts with a plant, which makes food from sunlight."},
    {10, "Grass, rabbit, fox: what eats the rabbit?", {"The fox", "The grass", "Nothing", "The sun"},
     "In this chain the grass feeds the rabbit, and the rabbit feeds the fox."},
    {10, "Where does a plant get its energy?", {"The Sun", "The soil", "Animals", "The rain"},
     "Plants use sunlight to make their own food. That energy passes up the chain."},
    {10, "What is an animal that hunts others called?", {"A predator", "Prey", "A producer", "A herbivore"},
     "A predator hunts other animals. An owl is a predator of mice."},
    {10, "What is an animal that is hunted called?", {"Prey", "A predator", "A producer", "A carnivore"},
     "Prey animals are hunted for food. A mouse is prey for an owl."},
    {10, "Why are plants called producers?", {"They make food", "They eat animals", "They hunt", "They sleep"},
     "Plants produce their own food from sunlight, air and water."},
    {10, "Grass, zebra, lion: which is the producer?", {"Grass", "Zebra", "Lion", "None"},
     "The grass makes food from sunlight. The zebra and the lion are consumers."},
    {10, "Leaf, caterpillar, bird: which is the prey?", {"Caterpillar", "Leaf", "Bird", "None"},
     "The bird hunts the caterpillar, so the caterpillar is its prey."},
    {10, "What do decomposers do?", {"Break down the dead", "Hunt at night", "Make sunlight", "Lay eggs"},
     "Worms, fungi and tiny bacteria break dead plants and animals down into soil."},
    {10, "Which of these is a decomposer?", {"Earthworm", "Lion", "Grass", "Eagle"},
     "Earthworms eat dead leaves and turn them into rich soil."},
    {10, "Grass, mouse, snake, hawk: what is at the top?", {"Hawk", "Snake", "Mouse", "Grass"},
     "The hawk eats the snake, and nothing in this chain eats the hawk."},
    {10, "What happens to foxes if the rabbits are gone?", {"Less food for them", "More food for them", "Nothing at all", "They turn to grass"},
     "Every link needs the one below it. No rabbits means hungry foxes."},
    {10, "Which of these is a consumer?", {"A rabbit", "Grass", "A tree", "Seaweed"},
     "Animals are consumers: they get their food by eating plants or other animals."},
    {10, "Seaweed, fish, seal: what does the seal eat?", {"Fish", "Seaweed", "Nothing", "Sand"},
     "Energy goes from the seaweed to the fish, then from the fish to the seal."},

    {10, "What is a food web?", {"Linked food chains", "A spider's web", "A bird's nest", "A fishing net"},
     "Most animals eat more than one thing, so food chains join up into a food web."},
    {10, "Why do food chains need the Sun?", {"Plants use its light", "It feeds lions", "It digs the soil", "It makes rain"},
     "Without sunlight plants could not make food, and every animal relies on plants."},
    {10, "What would happen to rabbits if foxes vanished?", {"More rabbits", "Fewer rabbits", "Rabbits would fly", "Nothing at all"},
     "With no foxes hunting them, there would be more rabbits eating more grass."},
    {10, "What is an animal at the top of a chain called?", {"A top predator", "A producer", "A decomposer", "Prey"},
     "A top predator, like an orca, has no animal that hunts it."},
    {10, "What does a scavenger eat?", {"Dead animals", "Only grass", "Sunlight", "Rocks"},
     "Scavengers eat animals that have already died, and so they clean up."},
    {10, "Which animal is a scavenger?", {"Vulture", "Cow", "Bee", "Rabbit"},
     "Vultures circle high up, looking for dead animals to eat."},
    {10, "Grass, grasshopper, frog, snake: what eats the frog?", {"Snake", "Grass", "Grasshopper", "Nothing"},
     "The energy passes from the grass to the grasshopper, to the frog, to the snake."},
    {10, "Plankton, krill, whale: what does the whale eat?", {"Krill", "Seaweed", "Sand", "Rocks"},
     "Tiny plankton feed krill, and a blue whale can eat millions of krill in a day."},
    {10, "Why are there fewer lions than zebras?", {"Each lion eats many", "Lions are lazy", "Zebras are faster", "Lions live alone"},
     "Energy is lost at every step up a chain, so there is food for only a few hunters."},
    {10, "What turns a dead tree back into soil?", {"Fungi and insects", "Lions", "The Moon", "Birds"},
     "Mushrooms, beetles and other decomposers slowly turn dead wood back into soil."},
    {10, "Where is a plant-eater in a food chain?", {"Second, after plants", "First", "At the top", "At the very end"},
     "A plant-eater eats the producer at the start of the chain, so it comes second."},

    // ---- 11. Life cycles ----
    {11, "What does a frog lay?", {"Eggs", "Seeds", "Tadpoles", "Froglets"},
     "A frog lays jelly-covered eggs, called frogspawn, in water."},
    {11, "What hatches from a frog's egg?", {"A tadpole", "A froglet", "A fish", "A caterpillar"},
     "A tadpole hatches from the egg. It lives in water and breathes with gills."},
    {11, "Which legs does a tadpole grow first?", {"Back legs", "Front legs", "All four", "None"},
     "A tadpole grows its back legs first, then its front legs."},
    {11, "What happens to a tadpole's tail?", {"It shrinks away", "It grows longer", "It falls off", "It turns to a leg"},
     "As the froglet grows, its body takes the tail back in until it is gone."},
    {11, "What hatches from a butterfly's egg?", {"A caterpillar", "A butterfly", "A tadpole", "A chick"},
     "A caterpillar hatches and spends its days eating leaves and growing."},
    {11, "What does a caterpillar change inside?", {"A chrysalis", "A nest", "A web", "An egg"},
     "Inside the chrysalis, the caterpillar's body becomes a butterfly."},
    {11, "What comes after the caterpillar?", {"Chrysalis", "Egg", "Butterfly", "Tadpole"},
     "Egg, caterpillar, chrysalis, butterfly: the four stages of its life."},
    {11, "What is the big change in a frog's life called?", {"Metamorphosis", "Migration", "Hibernation", "Camouflage"},
     "Metamorphosis means a change of shape: tadpole to frog, caterpillar to butterfly."},
    {11, "How long does a hen's egg take to hatch?", {"About 21 days", "About 2 days", "About a year", "About an hour"},
     "A hen sits on her eggs for about three weeks to keep them warm."},
    {11, "What does a chick break its egg with?", {"An egg tooth", "Its claws", "Its wings", "Its tail"},
     "A chick has a tiny bump on its beak, the egg tooth, to crack the shell."},
    {11, "What does a chick grow into?", {"A hen or rooster", "A duck", "A goose", "A frog"},
     "A chick grows into a hen if it is female, or a rooster if it is male."},
    {11, "Where does a chick grow before it hatches?", {"In an egg", "In a pouch", "In water", "In a chrysalis"},
     "The chick grows inside the egg, fed by the yolk."},
    {11, "Which of these hatches from an egg?", {"Crocodile", "Cow", "Dog", "Horse"},
     "Crocodiles lay eggs in a nest, and the mother guards them."},
    {11, "Which of these is born, not hatched?", {"Puppy", "Chick", "Tadpole", "Duckling"},
     "Most mammals, like dogs, give birth to live babies instead of laying eggs."},
    {11, "What is the last stage of a butterfly's life?", {"Butterfly", "Egg", "Caterpillar", "Chrysalis"},
     "The butterfly lays eggs, and the cycle starts again."},
    {11, "What does a caterpillar eat?", {"Leaves", "Meat", "Nectar", "Seeds"},
     "A caterpillar munches leaves. The butterfly it becomes sips nectar instead."},

    {11, "What does a chick grow before it can fly?", {"Flight feathers", "Fur", "Scales", "Gills"},
     "A chick is first covered in fluffy down, then grows the flight feathers it needs."},
    {11, "Where do salmon go to lay their eggs?", {"Up the river", "Into the desert", "Into trees", "Onto ice"},
     "Salmon swim back up the river where they hatched to lay their own eggs."},
    {11, "Which baby looks most like its parent?", {"Kitten", "Caterpillar", "Tadpole", "Grub"},
     "A kitten looks like a small cat, but a caterpillar looks nothing like a butterfly."},
    {11, "What is a set of eggs laid together called?", {"A clutch", "A litter", "A flock", "A herd"},
     "A clutch is a set of eggs laid together, like the eggs in one nest."},
    {11, "What does every baby mammal feed on first?", {"Milk", "Seeds", "Insects", "Leaves"},
     "Every baby mammal starts life drinking its mother's milk."},
    {11, "What does a newborn joey do first?", {"Climbs to the pouch", "Walks away", "Hatches", "Flies"},
     "A newborn joey, smaller than your thumb, crawls up into its mother's pouch."},
    {11, "Where do young mosquitoes live?", {"In water", "In sand", "In trees", "In snow"},
     "Mosquitoes lay eggs on water, and the wriggling young live there until they change."},
    {11, "How long is an elephant baby carried before birth?", {"About two years", "About a month", "About a week", "About ten years"},
     "An elephant mother carries her baby for about 22 months, longer than any land animal."},

    // ---- 12. How animals talk ----
    {12, "How do bees show each other the way to flowers?", {"They dance", "They sing", "They draw", "They point"},
     "A honeybee does a waggle dance that shows the others which way to fly."},
    {12, "Why does a dog wag its tail?", {"To show its mood", "To cool down", "To swat flies", "To swim"},
     "A wagging tail shows how a dog feels: often happy, sometimes nervous."},
    {12, "Why do birds sing?", {"To call to others", "To cool down", "To find water", "To grow"},
     "Birds sing to find a mate and to tell other birds which patch is theirs."},
    {12, "How do wolves call to their pack?", {"By howling", "By flashing", "By drumming", "By dancing"},
     "A wolf's howl carries a long way and helps the pack find each other."},
    {12, "What does a cat's purr usually mean?", {"It is content", "It is hungry", "It is scared", "It is cold"},
     "Cats usually purr when they are calm and happy, though some purr when hurt."},
    {12, "How do ants find their way to food?", {"Smell trails", "Maps", "Singing", "Stars"},
     "An ant that finds food leaves a scent trail, and the others follow it."},
    {12, "How do fireflies signal to each other?", {"Flashing lights", "Singing", "Dancing", "Hissing"},
     "Each kind of firefly has its own pattern of flashes to find a mate."},
    {12, "How do humpback whales talk?", {"With songs", "With lights", "With colors", "They cannot"},
     "Humpback whales sing long songs that travel a long way through the ocean."},
    {12, "What does a rattlesnake's rattle say?", {"Stay away", "Come closer", "I am hungry", "Hello"},
     "A rattlesnake shakes its rattle to warn bigger animals to keep away."},
    {12, "How do dolphins call each other?", {"Whistles and clicks", "Barking", "Flashing", "Drumming"},
     "Each dolphin has its own whistle, a little like a name."},
    {12, "Why does a male frog croak?", {"To call a mate", "To scare fish", "To cool down", "To find food"},
     "Male frogs croak to call females to the pond."},
    {12, "Why does a gorilla beat its chest?", {"To show strength", "To clean its fur", "To breathe", "To dance"},
     "A male gorilla beats his chest to show others how big and strong he is."},
    {12, "How does a cuttlefish send messages?", {"Changing color", "Singing", "Writing", "Howling"},
     "A cuttlefish can ripple waves of color over its skin to signal to others."},
    {12, "What does a skunk do before it sprays?", {"Stamps its feet", "Sings", "Sleeps", "Rolls over"},
     "A skunk stamps its feet and raises its tail as a warning first."},
    {12, "Why does a peacock spread its tail?", {"To attract a mate", "To fly", "To keep warm", "To hide"},
     "A male peacock fans out his bright tail to impress a peahen."},
    {12, "How do elephants greet each other?", {"Touching trunks", "Shaking hooves", "Barking", "Hissing"},
     "Elephants greet each other by touching or twisting their trunks together."},
    {12, "Why do monkeys groom each other?", {"To be friends", "To keep warm", "To cool off", "To hide"},
     "Picking through each other's fur keeps monkeys clean and their friendships strong."},
    {12, "What does a goose mean when it hisses?", {"Stay away", "Hello", "Feed me", "I am happy"},
     "A hissing goose is warning you to keep away from it or its babies."},
    {12, "What does a lion's roar tell other lions?", {"Keep off my land", "Bring rain", "I am lost", "I am sleepy"},
     "A lion's roar can be heard far away and tells other lions whose land it is."},
    {12, "How do prairie dogs warn of danger?", {"Special calls", "Flashing", "Drumming", "Writing"},
     "Prairie dogs have different calls for a hawk, a coyote or a person."},

    // ---- 13. Keeping animals safe ----
    {13, "What does endangered mean?", {"Few are left", "Very fast", "Very big", "Very loud"},
     "An endangered animal has so few left that it could die out completely."},
    {13, "What does extinct mean?", {"None are left", "Very old", "Asleep", "Hiding"},
     "An extinct animal is gone for ever, like the dodo and the dinosaurs."},
    {13, "Which bird is extinct?", {"Dodo", "Pigeon", "Robin", "Crow"},
     "The dodo lived on the island of Mauritius and was gone by about 1700."},
    {13, "What is the biggest danger to many animals?", {"Losing their homes", "Too much sun", "Rain", "Night"},
     "When forests are cut down or land is built on, animals lose their homes."},
    {13, "How does plastic harm sea animals?", {"They swallow it", "It feeds them", "It keeps them warm", "It helps them swim"},
     "Turtles and seabirds can mistake plastic for food or get tangled in it."},
    {13, "How can you help animals?", {"Pick up litter", "Feed them sweets", "Take their eggs", "Chase them"},
     "Picking up litter keeps it out of the rivers and seas where animals live."},
    {13, "What is a nature reserve?", {"Protected wild land", "A zoo shop", "A farm", "A city park"},
     "A nature reserve is land kept safe so that wild animals and plants can live there."},
    {13, "Which of these is endangered?", {"Tiger", "House cat", "Pigeon", "Rat"},
     "Only a few thousand tigers are left in the wild, so they are protected."},
    {13, "Why are bees important to people?", {"They pollinate crops", "They make milk", "They eat pests", "They dig soil"},
     "Bees carry pollen from flower to flower, which many fruits and vegetables need."},
    {13, "What can you plant to help bees?", {"Flowers", "Plastic", "Stones", "Nothing"},
     "Flowers give bees the nectar and pollen they need."},
    {13, "Which bird came back after being protected?", {"Bald eagle", "Dodo", "Woolly mammoth", "Dinosaur"},
     "Bald eagles were once rare, but protecting them helped their numbers grow again."},
    {13, "Why should you leave birds' eggs in the nest?", {"So chicks can hatch", "They are heavy", "They are sticky", "Birds like it"},
     "Taking eggs means fewer chicks, and some birds are already rare."},
    {13, "What is poaching?", {"Illegal hunting", "Feeding birds", "Planting trees", "Building nests"},
     "Poachers hunt protected animals, like rhinos and elephants, against the law."},
    {13, "Why are there more pandas now?", {"People protect them", "They eat meat now", "They moved to sea", "They lay eggs"},
     "Saving bamboo forests and protecting pandas helped their numbers rise."},
    {13, "How can a zoo help endangered animals?", {"Breeds them safely", "Sells them", "Paints them", "Hides them"},
     "Some zoos breed rare animals so that they can be returned to the wild."},
    {13, "How does warming hurt polar bears?", {"Sea ice melts", "More snow", "Less sun", "Too many fish"},
     "Polar bears hunt seals from the sea ice, which is melting earlier each year."},
    {13, "Why are coral reefs in danger?", {"Seas are warming", "Too many fish", "Too much sand", "The Moon"},
     "Water that is too warm makes corals lose their color, and can kill them."},
    {13, "What helps birds in a cold winter?", {"Seeds and water", "Sweets", "Salt", "Bread only"},
     "Seeds and fresh water help birds through cold weather when food is scarce."},
    {13, "Why are frogs in danger in many places?", {"Ponds are lost", "Too much rain", "Too many flies", "The Sun"},
     "Draining ponds and wetlands takes away the places frogs need to lay eggs."},
    {13, "What can get caught in fishing nets?", {"Dolphins and turtles", "Clouds", "Trees", "Birds' nests"},
     "Dolphins and turtles can be caught in nets meant for fish; special nets help them escape."},

    // ---- 14. Amazing animals ----
    {14, "What is the biggest animal ever known?", {"Blue whale", "Elephant", "Dinosaur", "Giraffe"},
     "A blue whale is longer than two school buses and heavier than any dinosaur found."},
    {14, "What is the fastest land animal?", {"Cheetah", "Lion", "Horse", "Ostrich"},
     "A cheetah can sprint at about 100 km an hour, but only for a short way."},
    {14, "What is the tallest animal?", {"Giraffe", "Elephant", "Ostrich", "Camel"},
     "A grown giraffe can stand taller than a double-decker bus."},
    {14, "How many hearts does an octopus have?", {"Three", "One", "Two", "Eight"},
     "An octopus has three hearts, and its blood is blue."},
    {14, "Which animal can doze standing up?", {"Horse", "Cat", "Dog", "Snake"},
     "A horse can lock its legs, so it can doze standing up without falling."},
    {14, "What is a group of fish called?", {"A school", "A herd", "A flock", "A pack"},
     "Fish swimming together are a school. Many eyes spot danger sooner."},
    {14, "What is a group of wolves called?", {"A pack", "A school", "A flock", "A herd"},
     "Wolves live and hunt together in a pack, which is usually one family."},
    {14, "Which bird can fly backwards?", {"Hummingbird", "Eagle", "Owl", "Penguin"},
     "A hummingbird beats its wings so fast they hum, and it can fly backwards."},
    {14, "How long can a giant tortoise live?", {"Over 100 years", "About 5 years", "About 20 years", "About 1 year"},
     "Giant tortoises can live for well over 100 years."},
    {14, "Which is the slowest mammal?", {"Sloth", "Cheetah", "Horse", "Rabbit"},
     "A sloth moves so slowly that tiny green plants grow in its fur."},
    {14, "Which animal can grow a new tail?", {"Lizard", "Dog", "Cat", "Horse"},
     "Many lizards can drop their tail to escape, then grow a new one."},
    {14, "How does a dolphin find fish in murky water?", {"With echoes", "By smell", "With its fins", "With a light"},
     "A dolphin clicks and listens for the echoes, which tell it where fish are."},
    {14, "How many arms does a starfish usually have?", {"Five", "Eight", "Six", "Ten"},
     "Most starfish have five arms, and can grow a lost one back."},
    {14, "Which is the biggest bird alive?", {"Ostrich", "Eagle", "Swan", "Penguin"},
     "The ostrich is the biggest bird alive, and it lays the biggest eggs."},
    {14, "Which animal rests half its brain at a time?", {"Dolphin", "Cow", "Cat", "Frog"},
     "A dolphin rests one half of its brain at a time, so it never forgets to breathe."},
    {14, "What is the smallest bird?", {"Bee hummingbird", "Sparrow", "Robin", "Wren"},
     "The bee hummingbird is only about as long as your thumb."},
    {14, "Which mammal can live the longest?", {"Bowhead whale", "Mouse", "Dog", "Horse"},
     "A bowhead whale can live for more than 200 years."},
    {14, "How many teeth can a shark grow in its life?", {"Thousands", "Ten", "Twenty", "One"},
     "Sharks lose teeth all the time and grow new ones, thousands in a lifetime."},
    {14, "What is a jellyfish mostly made of?", {"Water", "Bone", "Fur", "Feathers"},
     "A jellyfish is almost all water and has no brain, heart or bones."},
    {14, "Which animal has fingerprints like ours?", {"Koala", "Snake", "Fish", "Bird"},
     "A koala's fingerprints are so like ours that they are hard to tell apart."},
    {14, "Which fish can walk out of water?", {"Mudskipper", "Goldfish", "Shark", "Salmon"},
     "A mudskipper breathes air and can hop and climb on mangrove roots at low tide."},
};

constexpr uint16_t ROW_COUNT = sizeof(ROWS) / sizeof(ROWS[0]);

/* ---- The tables the generated questions are made from. ---- */

enum Group : uint8_t { MAMMAL, BIRD, FISH, REPTILE, AMPHIBIAN, INSECT, GROUP_COUNT };
constexpr uint8_t NONE = 0xFF;

constexpr const char* GROUP_NAMES[GROUP_COUNT] = {"Mammal", "Bird", "Fish", "Reptile",
                                                  "Amphibian", "Insect"};
constexpr const char* GROUP_FACTS[GROUP_COUNT] = {
    "Mammals have hair or fur and feed their babies milk. Whales and bats are mammals.",
    "Birds have feathers and lay eggs. Penguins and ostriches cannot fly, but are birds.",
    "Fish live in water and breathe with gills. A shark and a seahorse are both fish.",
    "Reptiles have dry, scaly skin. Snakes, lizards, turtles and crocodiles are reptiles.",
    "Amphibians start life in water, then most live on land. Frogs and newts are amphibians.",
    "Insects have six legs and three body parts. Bees, ants and butterflies are insects.",
};

struct GroupAnimal {
    const char* name;
    uint8_t group;
    uint8_t mixup;   // the group players wrongly put it in, offered first; NONE if none
};

constexpr GroupAnimal GROUP_ANIMALS[] = {
    {"Whale", MAMMAL, FISH},        {"Dolphin", MAMMAL, FISH},     {"Bat", MAMMAL, BIRD},
    {"Seal", MAMMAL, FISH},         {"Kangaroo", MAMMAL, NONE},    {"Elephant", MAMMAL, NONE},
    {"Mouse", MAMMAL, NONE},        {"Penguin", BIRD, FISH},       {"Ostrich", BIRD, MAMMAL},
    {"Eagle", BIRD, NONE},          {"Owl", BIRD, NONE},           {"Duck", BIRD, NONE},
    {"Shark", FISH, MAMMAL},        {"Seahorse", FISH, NONE},      {"Eel", FISH, REPTILE},
    {"Goldfish", FISH, NONE},       {"Snake", REPTILE, AMPHIBIAN}, {"Crocodile", REPTILE, AMPHIBIAN},
    {"Turtle", REPTILE, AMPHIBIAN}, {"Lizard", REPTILE, AMPHIBIAN}, {"Frog", AMPHIBIAN, REPTILE},
    {"Toad", AMPHIBIAN, REPTILE},   {"Newt", AMPHIBIAN, REPTILE},  {"Salamander", AMPHIBIAN, REPTILE},
    {"Bee", INSECT, NONE},          {"Ant", INSECT, NONE},         {"Butterfly", INSECT, BIRD},
    {"Beetle", INSECT, NONE},       {"Grasshopper", INSECT, NONE},
};
constexpr uint8_t GROUP_ANIMAL_COUNT = sizeof(GROUP_ANIMALS) / sizeof(GROUP_ANIMALS[0]);

/* Babies' names, each written once. CHICK and the PUP/PUPPY pair are named
 * because the filter in make() has to know them. */
enum Baby : uint8_t {
    CALF, CUB, JOEY, KITTEN, PUPPY, FOAL, LAMB, PIGLET, FAWN, DUCKLING, GOSLING,
    CYGNET, EAGLET, OWLET, TADPOLE, CATERPILLAR, PUP, CHICK, BABY_COUNT
};
constexpr const char* BABY_NAMES[BABY_COUNT] = {
    "Calf", "Cub", "Joey", "Kitten", "Puppy", "Foal", "Lamb", "Piglet", "Fawn",
    "Duckling", "Gosling", "Cygnet", "Eaglet", "Owlet", "Tadpole", "Caterpillar", "Pup", "Chick",
};
/* What is said after a baby question, one sentence per name: something
 * about that baby, not only its name again, so a wrong answer still teaches. */
constexpr const char* BABY_NOTES[BABY_COUNT] = {
    "Cows, elephants, whales and giraffes all have babies called calves.",
    "Lions, tigers and bears have cubs, which play-fight to learn to hunt.",
    "Kangaroos and koalas have joeys, which grow in their mother's pouch.",
    "A kitten is born with its eyes shut and opens them after about a week.",
    "A puppy is born blind and deaf, and depends on its mother at first.",
    "A foal, a baby horse, can stand and walk within hours of being born.",
    "A lamb knows its own mother by her bleat, even in a big flock.",
    "A mother pig can have ten or more piglets at a time.",
    "A fawn's white spots help it hide in the dappled light under trees.",
    "Ducklings follow the first thing they see moving, usually their mother.",
    "Goslings, baby geese, can swim within a day of hatching.",
    "Cygnets, baby swans, are fluffy and grey, and turn white as they grow.",
    "An eaglet stays in the nest for about three months before it flies.",
    "Owlets hatch covered in soft down and are fed by both parents.",
    "A frog's baby is a tadpole, which lives in water and slowly becomes a frog.",
    "A butterfly's baby is a caterpillar, which eats and grows, then changes.",
    "A seal pup has thick fat to keep it warm on the cold shore or ice.",
    "A chick hatches from its egg after about three weeks of being kept warm.",
};
/* Which kind of baby each name is, so the wrong names for a duckling are
 * other birds' babies rather than a calf: 0 mammal, 1 bird, 2 other. */
constexpr uint8_t BABY_KIND[BABY_COUNT] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
                                           1, 1, 1, 2, 2, 0, 1};
static_assert(BABY_KIND[FAWN] == 0 && BABY_KIND[DUCKLING] == 1 && BABY_KIND[OWLET] == 1 &&
                  BABY_KIND[TADPOLE] == 2 && BABY_KIND[PUP] == 0 && BABY_KIND[CHICK] == 1,
              "BABY_KIND has drifted from the Baby enum");

struct BabyAnimal {
    const char* name;
    uint8_t baby;
};

constexpr BabyAnimal BABY_ANIMALS[] = {
    {"Cow", CALF},        {"Elephant", CALF},  {"Whale", CALF},      {"Giraffe", CALF},
    {"Lion", CUB},        {"Tiger", CUB},      {"Bear", CUB},        {"Kangaroo", JOEY},
    {"Koala", JOEY},      {"Cat", KITTEN},     {"Dog", PUPPY},       {"Horse", FOAL},
    {"Sheep", LAMB},      {"Pig", PIGLET},      {"Deer", FAWN},
    {"Duck", DUCKLING},   {"Goose", GOSLING},  {"Swan", CYGNET},     {"Eagle", EAGLET},
    {"Owl", OWLET},       {"Frog", TADPOLE},   {"Butterfly", CATERPILLAR},
    {"Seal", PUP},        {"Chicken", CHICK},
};
constexpr uint8_t BABY_ANIMAL_COUNT = sizeof(BABY_ANIMALS) / sizeof(BABY_ANIMALS[0]);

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
    {"Cow", PLANTS},       {"Horse", PLANTS},     {"Sheep", PLANTS},     {"Rabbit", PLANTS},
    {"Elephant", PLANTS},  {"Giraffe", PLANTS},   {"Deer", PLANTS},      {"Kangaroo", PLANTS},
    {"Koala", PLANTS},     {"Camel", PLANTS},
    {"Lion", ANIMALS},     {"Tiger", ANIMALS},    {"Cat", ANIMALS},      {"Wolf", ANIMALS},
    {"Shark", ANIMALS},    {"Eagle", ANIMALS},    {"Owl", ANIMALS},      {"Crocodile", ANIMALS},
    {"Snake", ANIMALS},    {"Polar bear", ANIMALS},
    {"Brown bear", BOTH},  {"Pig", BOTH},         {"Chicken", BOTH},     {"Raccoon", BOTH},
    {"Fox", BOTH},         {"Crow", BOTH},        {"Rat", BOTH},         {"Chimpanzee", BOTH},
};
constexpr uint8_t DIET_ANIMAL_COUNT = sizeof(DIET_ANIMALS) / sizeof(DIET_ANIMALS[0]);

constexpr const char* DIET_QUESTIONS[DIET_COUNT] = {
    "Which of these eats only plants?",
    "Which of these eats only other animals?",
    "Which of these eats both plants and animals?",
};
constexpr const char* DIET_FACTS[DIET_COUNT] = {
    "Animals that eat only plants are herbivores, like cows, deer and rabbits.",
    "Animals that eat only other animals are carnivores, like lions and sharks.",
    "Animals that eat plants and animals are omnivores, like bears and pigs.",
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
    {"Camel", DESERT},         {"Fennec fox", DESERT},    {"Meerkat", DESERT},
    {"Toucan", RAINFOREST},    {"Sloth", RAINFOREST},     {"Jaguar", RAINFOREST},
    {"Orangutan", RAINFOREST}, {"Poison dart frog", RAINFOREST},
    {"Octopus", OCEAN},        {"Jellyfish", OCEAN},      {"Dolphin", OCEAN},
    {"Shark", OCEAN},          {"Seahorse", OCEAN},       {"Sea turtle", OCEAN},
    {"Polar bear", POLAR},     {"Emperor penguin", POLAR}, {"Walrus", POLAR},
    {"Arctic fox", POLAR},     {"Snowy owl", POLAR},
    {"Cow", FARM},             {"Sheep", FARM},           {"Pig", FARM},
    {"Goat", FARM},            {"Hen", FARM},             {"Horse", FARM},
};
constexpr uint8_t HOME_ANIMAL_COUNT = sizeof(HOME_ANIMALS) / sizeof(HOME_ANIMALS[0]);

constexpr const char* HOME_QUESTIONS[HOME_COUNT] = {
    "Which of these lives in the desert?",
    "Which of these lives in the rainforest?",
    "Which of these lives in the ocean?",
    "Which of these lives near the North or South Pole?",
    "Which of these is a farm animal?",
};
constexpr const char* HOME_FACTS[HOME_COUNT] = {
    "Desert animals can go a long time without water and hide from the midday heat.",
    "Rainforests are hot and wet all year, full of trees to climb and hide in.",
    "The ocean covers most of the Earth. Its animals swim, float or crawl on the seabed.",
    "Polar animals keep warm with thick fur, feathers, or a layer of fat called blubber.",
    "Farm animals are looked after by people, who keep them for milk, eggs, wool and more.",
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

/* A question as the screen shows it. options[0] is the answer. */
struct Question {
    char text[TEXT_MAX];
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

/* "a" or "an" before a word, by its first letter. */
inline const char* article(const char* word) {
    const char c = static_cast<char>(word[0] | 0x20);
    return (c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u') ? "an" : "a";
}

/* A name as it reads inside a sentence: "Whale" -> "whale". */
inline void lower(const char* in, char* out, size_t len) {
    size_t i = 0;
    for (; in[i] != '\0' && i + 1 < len; ++i) {
        const char c = in[i];
        out[i] = (c >= 'A' && c <= 'Z') ? static_cast<char>(c + 32) : c;
    }
    out[i] = '\0';
}

}  // namespace detail

/* Question `item` of `level` (item < poolSize(level)). */
inline void make(uint8_t level, uint16_t item, uint32_t seed, Question& q) {
    level = clampLevel(level);
    uint32_t s = seed == 0 ? 0x2545F491u : seed;
    const uint8_t rows = rowCount(level);
    if (item < rows) {
        uint16_t k = item;
        for (uint16_t i = 0; i < ROW_COUNT; ++i) {
            if (ROWS[i].level != level) continue;
            if (k-- == 0) {
                snprintf(q.text, TEXT_MAX, "%s", ROWS[i].question);
                for (uint8_t o = 0; o < 4; ++o) snprintf(q.options[o], OPTION_MAX, "%s", ROWS[i].options[o]);
                snprintf(q.fact, FACT_MAX, "%s", ROWS[i].fact);
                return;
            }
        }
    }
    const uint8_t gen = generatedCount(level);
    if (gen == 0) {
        make(level, 0, seed, q);
        return;
    }
    const uint8_t g = static_cast<uint8_t>((item - rows) % gen);
    char name[24];
    if (level == GROUPS_LEVEL) {
        const GroupAnimal& a = GROUP_ANIMALS[g];
        detail::lower(a.name, name, sizeof(name));
        snprintf(q.text, TEXT_MAX, "What kind of animal is %s %s?", detail::article(name), name);
        snprintf(q.options[0], OPTION_MAX, "%s", GROUP_NAMES[a.group]);
        detail::fillWrong(q, [](uint8_t c) { return GROUP_NAMES[c]; }, GROUP_COUNT, a.group, a.mixup, s,
                          [](uint8_t) { return true; }, [](uint8_t) { return true; });
        snprintf(q.fact, FACT_MAX, "%s", GROUP_FACTS[a.group]);
    } else if (level == BABIES_LEVEL) {
        const BabyAnimal& a = BABY_ANIMALS[g];
        detail::lower(a.name, name, sizeof(name));
        snprintf(q.text, TEXT_MAX, "What is a baby %s called?", name);
        snprintf(q.options[0], OPTION_MAX, "%s", BABY_NAMES[a.baby]);
        const uint8_t ans = a.baby;
        detail::fillWrong(q, [](uint8_t c) { return BABY_NAMES[c]; }, BABY_COUNT, ans, NONE, s,
                          [ans](uint8_t c) { return babyWrongOk(ans, c); },
                          [ans](uint8_t c) { return BABY_KIND[c] == BABY_KIND[ans]; });
        snprintf(q.fact, FACT_MAX, "%s", BABY_NOTES[ans]);
    } else if (level == DIET_LEVEL) {
        const DietAnimal& a = DIET_ANIMALS[g];
        snprintf(q.text, TEXT_MAX, "%s", DIET_QUESTIONS[a.diet]);
        snprintf(q.options[0], OPTION_MAX, "%s", a.name);
        const uint8_t diet = a.diet;
        detail::fillWrong(q, [](uint8_t c) { return DIET_ANIMALS[c].name; }, DIET_ANIMAL_COUNT, g, NONE, s,
                          [diet](uint8_t c) { return dietWrongOk(diet, DIET_ANIMALS[c].diet); },
                          [](uint8_t) { return true; });
        snprintf(q.fact, FACT_MAX, "%s", DIET_FACTS[a.diet]);
    } else {   // HOMES_LEVEL
        const HomeAnimal& a = HOME_ANIMALS[g];
        snprintf(q.text, TEXT_MAX, "%s", HOME_QUESTIONS[a.home]);
        snprintf(q.options[0], OPTION_MAX, "%s", a.name);
        const uint8_t home = a.home;
        detail::fillWrong(q, [](uint8_t c) { return HOME_ANIMALS[c].name; }, HOME_ANIMAL_COUNT, g, NONE, s,
                          [home](uint8_t c) { return !homesConflict(home, HOME_ANIMALS[c].home); },
                          [](uint8_t) { return true; });
        snprintf(q.fact, FACT_MAX, "%s", HOME_FACTS[a.home]);
    }
}

}  // namespace AnimalsCourse
