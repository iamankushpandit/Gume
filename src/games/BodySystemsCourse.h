// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

#include <stddef.h>
#include <stdint.h>

#include "HumanBodyArt.h"
#include "ui/Lang.h"

/* WHAT BODY SYSTEMS TEACHES -- THE WHOLE COURSE, LEVEL BY LEVEL.
 *
 * Human Body asks about parts: what they are called and where they are. This
 * is about how the parts work together. Level 1 meets the ten systems, 2 to
 * 11 take one each, and 12 has them working at once.
 *
 * Most questions are done rather than read, and most are made from three
 * tables, so that a level has many questions out of few words:
 *
 *   Order  four steps of a JOURNEY, tapped one after the other
 *   Next   the way so far, and the player taps the body where it goes next
 *   Odd    three PARTS of the system and one that is not in it
 *   Pick   the part for a job (`ask` of a PART); the system for a job (JOBS)
 *          or for a part lit on the body; and a few written ROWS, some with
 *          two or three right answers
 *
 * The wrong answers are the system's own other parts, or the way's other
 * steps, which are what a part is mixed up with. A part that two systems use
 * says so in `fits`, and is never the odd one out of either.
 *
 * Everything is kept in English and translated as it is drawn, so a question
 * is only pointers into these tables: no text is composed or copied.
 *
 * SOURCES. The letters beside each entry are the pages found to say what it
 * says, in their own words: a capital was read, a small letter was seen only
 * in a search's extract of the page. Many entries have one page, not two. A
 * comparison ("as floppy as a jellyfish") is ours, and so is a sentence of
 * plain sense. Where no page said it, it was taken out. The two about catching
 * a ball have no letter: pages say each step, none was found to say the whole.
 *   [N] nhs.uk                    [M] medlineplus.gov, with its encyclopedia
 *   [K] kidshealth.org, now nemours.org/kidshealth
 *   [C] my.clevelandclinic.org
 *   [O] OpenStax, Anatomy and Physiology 2e
 *   [I] nih.gov: NHLBI (heart, lungs, blood), NIDDK (digestion, kidneys,
 *       hormones), NIAMS (bones, muscles, skin), NEI (eyes), NIDCD (ears)
 *
 * Hormones are taught as growth, sleep, energy and fright.
 *
 * Pure C++, no Arduino. test/host/body_systems_course_test.cpp makes every
 * question of every level. */
namespace BodySystemsCourse {

constexpr uint8_t LEVEL_COUNT = 12;

/* In level order: level 2 is Bones and level 11 Hormones. */
enum System : uint8_t {
    BONES, MUSCLES, BREATHING, BLOOD, DIGESTION, NERVES, SENSES, WATER, DEFENCES, HORMONES,
    SYSTEM_COUNT,
    NO_SYSTEM = SYSTEM_COUNT
};

inline uint8_t clampLevel(uint8_t level) {
    return level == 0 ? 1 : (level > LEVEL_COUNT ? LEVEL_COUNT : level);
}
/* The system a level is about; levels 1 and 12 are about them all. */
inline uint8_t systemOf(uint8_t level) {
    level = clampLevel(level);
    return level == 1 || level == LEVEL_COUNT ? static_cast<uint8_t>(NO_SYSTEM)
                                              : static_cast<uint8_t>(level - 2);
}

struct LevelText {
    const char* name;
    const char* intro;
};
constexpr LevelText LEVELS[LEVEL_COUNT] = {
    {Lang::key("Meet the systems"),
     Lang::key("Your body is a team of systems. Each has a job, and they help each other.")},
    {Lang::key("Bones"),
     Lang::key("Bones hold you up, guard the soft parts and give muscles something to pull.")},
    {Lang::key("Muscles"),
     Lang::key("Your brain sends a message, a muscle pulls on a bone, and you move.")},
    {Lang::key("Lungs and breath"),
     Lang::key("Air comes in, its oxygen goes into your blood, and used air goes out.")},
    {Lang::key("Heart and blood"),
     Lang::key("Your heart sends blood to your lungs, and then all round your body.")},
    {Lang::key("Digestion"),
     Lang::key("Food travels down a long tube, and your body takes what it needs.")},
    {Lang::key("Nerves"),
     Lang::key("A touch sends a message to your brain, and your brain sends one back.")},
    {Lang::key("Skin and senses"),
     Lang::key("Skin, eyes, ears, nose and tongue tell your brain about the world.")},
    {Lang::key("Kidneys and water"),
     Lang::key("Kidneys clean your blood. Waste and spare water leave as urine.")},
    {Lang::key("Defences"),
     Lang::key("Germs try to get in. Your body blocks them, finds them and fights them.")},
    {Lang::key("Hormones"),
     Lang::key("Glands put messages into your blood, and blood carries them everywhere.")},
    {Lang::key("All together"),
     Lang::key("Running, eating or being ill: your systems always work as a team.")},
};
inline const char* levelName(uint8_t level) { return LEVELS[clampLevel(level) - 1].name; }
inline const char* systemName(uint8_t system) { return LEVELS[system + 1].name; }

/* A place on the figure of HumanBodyArt, in its pixels, and the drawing that
 * stands there: an organ, a bone (BONE_ART + its number) or none. */
constexpr uint8_t BONE_ART = 0x20;
constexpr uint8_t NO_ART = 0xFF;
struct Spot {
    uint8_t x, y;
    uint8_t art;
};
constexpr Spot NOWHERE = {0, 0, NO_ART};
inline bool somewhere(const Spot& s) { return s.y != 0; }
constexpr uint8_t bone(uint8_t b) { return static_cast<uint8_t>(BONE_ART + b); }

constexpr uint16_t in(uint8_t a) { return static_cast<uint16_t>(1u << a); }
constexpr uint16_t in(uint8_t a, uint8_t b) { return static_cast<uint16_t>(in(a) | in(b)); }
constexpr uint16_t in(uint8_t a, uint8_t b, uint8_t c) { return static_cast<uint16_t>(in(a, b) | in(c)); }
constexpr uint16_t in(uint8_t a, uint8_t b, uint8_t c, uint8_t d) { return static_cast<uint16_t>(in(a, b, c) | in(d)); }

struct Part {
    const char* name;
    const char* ask;    // the question it alone answers among its system's
    const char* fact;
    Spot spot;
    uint8_t system;
    uint16_t fits;      // every system it belongs to
};

namespace A = HumanBodyArt;
inline constexpr Part PARTS[] = {
    // Bones
    {Lang::key("Skull"), Lang::key("What guards your brain?"),                                               // K O
     Lang::key("Your skull is a helmet of bone round your brain."),
     {40, 7, bone(A::BONE_SKULL)}, BONES, in(BONES)},
    {Lang::key("Ribs"), Lang::key("What makes a cage round your lungs?"),                                    // K O
     Lang::key("Your ribs move as you breathe, and guard your heart too."),
     {30, 52, bone(A::BONE_RIBS)}, BONES, in(BONES, BREATHING)},
    {Lang::key("Spine"), Lang::key("What holds your back upright?"),                                         // K O
     Lang::key("Your spine is a stack of small bones called vertebrae."),
     {40, 70, bone(A::BONE_SPINE)}, BONES, in(BONES)},
    {Lang::key("Thigh bone"), Lang::key("Which bone is your longest?"),                                      // O k
     Lang::key("Your thigh bone, the femur, is your longest and strongest."),
     {29, 108, bone(A::BONE_FEMUR)}, BONES, in(BONES)},
    {Lang::key("Pelvis"), Lang::key("What joins your legs to your spine?"),                                  // O
     Lang::key("Your pelvis is a strong ring that passes your weight to your legs."),
     {31, 84, bone(A::BONE_PELVIS)}, BONES, in(BONES)},
    {Lang::key("Bone marrow"), Lang::key("What is soft, deep inside some bones?"),                           // K O
     Lang::key("Marrow, the soft middle of some bones, makes blood cells all day."),
     NOWHERE, BONES, in(BONES, BLOOD, DEFENCES)},
    // Muscles
    {Lang::key("Biceps"), Lang::key("What bends your arm?"),                                                 // K O
     Lang::key("Muscles only pull. Your biceps pulls, and your arm bends."),
     {21, 53, A::ORGAN_BICEPS}, MUSCLES, in(MUSCLES)},
    {Lang::key("Triceps"), Lang::key("What straightens your arm?"),                                          // K O
     Lang::key("Biceps and triceps take turns: one pulls while the other rests."),
     NOWHERE, MUSCLES, in(MUSCLES)},
    {Lang::key("Thigh muscle"), Lang::key("What straightens your knee?"),                                    // O
     Lang::key("The big muscles on the front of your thigh kick a ball."),
     {29, 110, A::ORGAN_QUADRICEPS}, MUSCLES, in(MUSCLES)},
    {Lang::key("Calf muscle"), Lang::key("What lifts your heel?"),                                           // O
     Lang::key("Your calf muscle pulls your heel up at every step."),
     {28, 141, A::ORGAN_CALF}, MUSCLES, in(MUSCLES)},
    {Lang::key("Tendon"), Lang::key("What ties a muscle to a bone?"),                                        // K O
     Lang::key("A muscle pulls its tendon, and the tendon pulls the bone."),
     NOWHERE, MUSCLES, in(MUSCLES, BONES)},
    // Breathing
    {Lang::key("Nose"), Lang::key("What first warms and cleans air?"),                                       // K O
     Lang::key("Hairs and sticky mucus in your nose catch dust and germs."),
     {40, 16, NO_ART}, BREATHING, in(BREATHING, SENSES, DEFENCES, NERVES)},
    {Lang::key("Windpipe"), Lang::key("What carries air down your neck?"),                                   // K O
     Lang::key("Rings of springy cartilage keep your windpipe open."),
     {40, 31, A::ORGAN_WINDPIPE}, BREATHING, in(BREATHING, DEFENCES)},
    {Lang::key("Air tubes"), Lang::key("What branches like a tree in your lungs?"),                          // K O
     Lang::key("They get thinner and thinner, all the way to the air sacs."),
     {34, 44, NO_ART}, BREATHING, in(BREATHING, DEFENCES)},
    {Lang::key("Air sacs"), Lang::key("Where does oxygen enter your blood?"),                                // K O
     Lang::key("You have millions of air sacs. Their walls are very thin."),
     {29, 54, A::ORGAN_LUNGS}, BREATHING, in(BREATHING, BLOOD)},
    {Lang::key("Diaphragm"), Lang::key("What moves down to pull air in?"),                                   // K O
     Lang::key("It is a wide, flat muscle under your lungs."),
     {47, 56, A::ORGAN_DIAPHRAGM}, BREATHING, in(BREATHING, MUSCLES)},
    // Heart and blood
    {Lang::key("Heart"), Lang::key("What pumps your blood?"),                                                // I O
     Lang::key("Your heart is a muscle about as big as your fist."),
     {41, 49, A::ORGAN_HEART}, BLOOD, in(BLOOD, MUSCLES)},
    {Lang::key("Arteries"), Lang::key("What carries blood away from your heart?"),                           // K O
     Lang::key("Artery walls are thick, because the heart pushes hard."),
     NOWHERE, BLOOD, in(BLOOD)},
    {Lang::key("Blood veins"), Lang::key("What brings blood back to your heart?"),                           // K O
     Lang::key("Valves in many veins stop blood from slipping back."),
     NOWHERE, BLOOD, in(BLOOD)},
    {Lang::key("Capillaries"), Lang::key("Which blood vessels are thinnest?"),                               // K O
     Lang::key("Here oxygen and food pass from your blood to your cells."),
     NOWHERE, BLOOD, in(BLOOD)},
    {Lang::key("Red blood cells"), Lang::key("What in your blood carries oxygen?"),                          // K c
     Lang::key("Red blood cells carry oxygen, and they make blood red."),
     NOWHERE, BLOOD, in(BLOOD)},
    {Lang::key("Platelets"), Lang::key("What helps a cut stop bleeding?"),                                   // K c
     Lang::key("Platelets stick together and plug the cut."),
     NOWHERE, BLOOD, in(BLOOD, DEFENCES)},
    // Digestion
    {Lang::key("Teeth"), Lang::key("What cuts and crushes your food?"),                                      // K I
     Lang::key("Small pieces are easier to swallow and to digest."),
     {40, 19, NO_ART}, DIGESTION, in(DIGESTION, BONES)},
    {Lang::key("Food pipe"), Lang::key("What takes food to your stomach?"),                                  // K I
     Lang::key("Its muscles push the food along in waves."),
     {41, 38, A::ORGAN_FOOD_PIPE}, DIGESTION, in(DIGESTION, MUSCLES)},
    {Lang::key("Stomach"), Lang::key("What mixes food with strong acid?"),                                   // K I
     Lang::key("The acid breaks food up and kills many germs."),
     {47, 63, A::ORGAN_STOMACH}, DIGESTION, in(DIGESTION, DEFENCES, MUSCLES)},
    {Lang::key("Small intestine"), Lang::key("Where does most food enter your blood?"),                      // K I
     Lang::key("It is long and folded, so it can soak up a lot."),
     {40, 80, A::ORGAN_INTESTINES}, DIGESTION, in(DIGESTION, MUSCLES)},
    {Lang::key("Large intestine"), Lang::key("What soaks up water at the end?"),                             // K I
     Lang::key("It takes back water. What is left becomes poo."),
     {30, 73, A::ORGAN_INTESTINES}, DIGESTION, in(DIGESTION, MUSCLES, WATER)},
    {Lang::key("Liver"), Lang::key("What makes bile to help with fat?"),                                     // K I
     Lang::key("Food never goes through your liver. It sends its bile in."),
     {31, 61, A::ORGAN_LIVER}, DIGESTION, in(DIGESTION, WATER, BLOOD)},
    // Nerves
    {Lang::key("Brain"), Lang::key("What makes the plans?"),                                                 // K
     Lang::key("Your brain takes in messages and decides what to do."),
     {40, 8, A::ORGAN_BRAIN}, NERVES, in(NERVES, SENSES, HORMONES)},
    {Lang::key("Spinal cord"), Lang::key("What runs down inside your spine?"),                               // K O
     Lang::key("Messages go up and down it, between brain and body."),
     {40, 60, A::ORGAN_SPINAL_CORD}, NERVES, in(NERVES, SENSES)},
    {Lang::key("Leg nerve"), Lang::key("What runs from your back down to your toes?"),                       // K
     Lang::key("Nerves branch out from your spinal cord to every part."),
     {31, 122, NO_ART}, NERVES, in(NERVES, SENSES)},
    {Lang::key("Reflex"), Lang::key("What moves you before you think?"),                                     // C O
     Lang::key("A reflex can turn round in your spinal cord, to be quick."),
     NOWHERE, NERVES, in(NERVES, MUSCLES, SENSES)},
    {Lang::key("Nerve cell"), Lang::key("What is too small to see, but passes messages on?"),                // K
     Lang::key("Nerve cells, called neurons, pass a message one to the next."),
     NOWHERE, NERVES, in(NERVES, SENSES)},
    // Skin and senses
    {Lang::key("Skin"), Lang::key("What feels touch all over you?"),                                         // K c
     Lang::key("Skin is your biggest organ, and it keeps germs out."),
     {11, 88, NO_ART}, SENSES, in(SENSES, DEFENCES, WATER, NERVES)},
    {Lang::key("Eyes"), Lang::key("What turns light into messages?"),                                        // I
     Lang::key("Your brain turns the messages from your eyes into a picture."),
     {36, 11, NO_ART}, SENSES, in(SENSES, NERVES)},
    {Lang::key("Ears"), Lang::key("What turns sound into messages?"),                                        // K I
     Lang::key("Your ears also help you to balance."),
     {49, 13, NO_ART}, SENSES, in(SENSES, BONES, NERVES)},
    {Lang::key("Tongue"), Lang::key("What tells sweet from salty?"),                                         // c i
     Lang::key("Taste buds on your tongue taste. Your nose adds the flavour."),
     {40, 20, NO_ART}, SENSES, in(SENSES, DIGESTION, MUSCLES, NERVES)},
    {Lang::key("Sweat glands"), Lang::key("What in your skin cools you down?"),                              // O c
     Lang::key("As sweat dries, it takes heat away from your skin."),
     NOWHERE, SENSES, in(SENSES, WATER, DEFENCES)},
    // Kidneys and water
    {Lang::key("Kidneys"), Lang::key("Which two organs clean your blood?"),                                  // I c
     Lang::key("Your kidneys clean all your blood many times a day."),
     {34, 67, A::ORGAN_KIDNEYS}, WATER, in(WATER, BLOOD, HORMONES)},
    {Lang::key("Ureters"), Lang::key("What takes urine to your bladder?"),                                   // I
     Lang::key("A thin tube runs down from each kidney."),
     {37, 80, NO_ART}, WATER, in(WATER, MUSCLES)},
    {Lang::key("Bladder"), Lang::key("What stores your urine?"),                                             // I
     Lang::key("It stretches as it fills, and tells your brain it is time."),
     {40, 92, A::ORGAN_BLADDER}, WATER, in(WATER, MUSCLES)},
    {Lang::key("Kidney filters"), Lang::key("Which tiny parts sieve your blood?"),                           // I
     Lang::key("Each kidney has about a million tiny filters."),
     NOWHERE, WATER, in(WATER, BLOOD)},
    // Defences
    {Lang::key("White blood cells"), Lang::key("What hunts germs inside you?"),                              // K i
     Lang::key("Some white blood cells swallow germs whole."),
     NOWHERE, DEFENCES, in(DEFENCES, BLOOD)},
    {Lang::key("Tears"), Lang::key("What washes dust from your eyes?"),                                      // M i c
     Lang::key("Tears have something in them that harms germs."),
     NOWHERE, DEFENCES, in(DEFENCES, SENSES, WATER)},
    {Lang::key("Mucus"), Lang::key("What traps germs in your nose?"),                                        // O c
     Lang::key("Mucus is sticky. You blow it out or swallow it, germs and all."),
     NOWHERE, DEFENCES, in(DEFENCES, BREATHING, DIGESTION)},
    {Lang::key("Lymph nodes"), Lang::key("What swells when germs are caught?"),                              // m c
     Lang::key("Lumps in your neck can be lymph nodes busy with a cold."),
     {24, 44, NO_ART}, DEFENCES, in(DEFENCES, BLOOD)},
    {Lang::key("Antibodies"), Lang::key("What sticks to one kind of germ?"),                                 // c i
     Lang::key("Each antibody fits one germ, as a key fits a lock."),
     NOWHERE, DEFENCES, in(DEFENCES, BLOOD)},
    // Hormones
    {Lang::key("Pituitary"), Lang::key("Which gland tells other glands what to do?"),                        // K c
     Lang::key("It is as small as a pea, and it helps you grow."),
     {40, 13, NO_ART}, HORMONES, in(HORMONES, NERVES, WATER)},
    {Lang::key("Thyroid"), Lang::key("Which gland sets how fast you use energy?"),                           // K c
     Lang::key("Your thyroid is at the front of your neck, like a butterfly."),
     {40, 27, NO_ART}, HORMONES, in(HORMONES)},
    {Lang::key("Adrenal glands"), Lang::key("What makes adrenaline in a fright?"),                           // K c
     Lang::key("Adrenaline makes your heart beat faster, ready to run."),
     {34, 60, NO_ART}, HORMONES, in(HORMONES, NERVES, WATER)},
    {Lang::key("Pancreas"), Lang::key("What makes insulin?"),                                                // K i
     Lang::key("Insulin lets sugar go from your blood into your cells."),
     {45, 68, NO_ART}, HORMONES, in(HORMONES, DIGESTION)},
    {Lang::key("Pineal gland"), Lang::key("Which gland helps you feel sleepy?"),                             // K c
     Lang::key("It makes melatonin when it gets dark."),
     NOWHERE, HORMONES, in(HORMONES, NERVES)},
};
constexpr uint8_t PART_COUNT = sizeof(PARTS) / sizeof(PARTS[0]);

/* Something that travels, or happens, in one order. With `spots` it can be
 * followed on the body too. */
constexpr uint8_t STEPS_MAX = 6;
struct Step {
    const char* name;
    Spot spot;
};
struct Journey {
    uint8_t level;
    uint8_t count;
    const char* text;
    const char* fact;
    Step steps[STEPS_MAX];
};
constexpr Step END = {nullptr, NOWHERE};
inline constexpr Journey JOURNEYS[] = {
    {2, 6, Lang::key("You stand up. Your weight goes down to the ground."),                                  // O
     Lang::key("Each bone hands your weight to the next one down."),
     {{Lang::key("Skull"), {40, 7, bone(A::BONE_SKULL)}},
      {Lang::key("Spine"), {40, 62, bone(A::BONE_SPINE)}},
      {Lang::key("Pelvis"), {31, 84, bone(A::BONE_PELVIS)}},
      {Lang::key("Thigh bone"), {29, 108, bone(A::BONE_FEMUR)}},
      {Lang::key("Shin bone"), {31, 146, bone(A::BONE_SHIN)}},
      {Lang::key("Foot bones"), {26, 173, bone(A::BONE_FOOT)}}}},
    {2, 4, Lang::key("A broken bone mends itself."),                                                         // M O
     Lang::key("A cast only holds the bone still. The bone does the mending."),
     {{Lang::key("Blood clot forms"), NOWHERE}, {Lang::key("Soft bridge grows"), NOWHERE},
      {Lang::key("Hard bone grows"), NOWHERE}, {Lang::key("Bone gets its shape"), NOWHERE}, END, END}},
    {3, 6, Lang::key("You decide to bend your arm."),                                                        // K
     Lang::key("The message takes far less than a second."),
     {{Lang::key("Brain"), {40, 8, A::ORGAN_BRAIN}},
      {Lang::key("Spinal cord"), {40, 34, A::ORGAN_SPINAL_CORD}},
      {Lang::key("Arm nerve"), {27, 38, NO_ART}},
      {Lang::key("Biceps"), {21, 53, A::ORGAN_BICEPS}},
      {Lang::key("Tendon"), {18, 64, NO_ART}},
      {Lang::key("Forearm bone"), {14, 80, bone(A::BONE_FOREARM)}}}},
    {4, 6, Lang::key("You breathe in. Follow the air."),                                                     // K
     Lang::key("Used air goes back out the same way."),
     {{Lang::key("Nose"), {40, 15, NO_ART}},
      {Lang::key("Throat"), {40, 23, NO_ART}},
      {Lang::key("Windpipe"), {40, 32, A::ORGAN_WINDPIPE}},
      {Lang::key("Air tubes"), {34, 44, NO_ART}},
      {Lang::key("Air sacs"), {29, 55, A::ORGAN_LUNGS}},
      {Lang::key("Blood to the heart"), {42, 50, A::ORGAN_HEART}}}},
    {4, 4, Lang::key("How does a breath begin?"),                                                            // O k
     Lang::key("Lungs cannot pull air in alone. The diaphragm does most of it."),
     {{Lang::key("Diaphragm pulls down"), NOWHERE}, {Lang::key("Chest gets bigger"), NOWHERE},
      {Lang::key("Air rushes in"), NOWHERE}, {Lang::key("Oxygen enters blood"), NOWHERE}, END, END}},
    {5, 6, Lang::key("Blood leaves your toes. Follow it round."),                                            // K O
     Lang::key("One trip round takes a minute or less when you rest."),
     {{Lang::key("Blood veins"), NOWHERE}, {Lang::key("Heart, right side"), NOWHERE},
      {Lang::key("Lungs"), NOWHERE}, {Lang::key("Heart, left side"), NOWHERE},
      {Lang::key("Arteries"), NOWHERE}, {Lang::key("Capillaries"), NOWHERE}}},
    {5, 5, Lang::key("Blood takes oxygen from your lungs to your toes."),                                    // K
     Lang::key("Then veins bring the blood all the way back up."),
     {{Lang::key("Lungs"), {29, 48, A::ORGAN_LUNGS}},
      {Lang::key("Heart"), {42, 50, A::ORGAN_HEART}},
      {Lang::key("Belly artery"), {41, 72, NO_ART}},
      {Lang::key("Thigh artery"), {49, 108, NO_ART}},
      {Lang::key("Toes"), {54, 176, NO_ART}}, END}},
    {6, 5, Lang::key("You eat an apple. Follow it down."),                                                   // K I
     Lang::key("The whole trip can take a day or more."),
     {{Lang::key("Mouth"), {40, 19, NO_ART}},
      {Lang::key("Food pipe"), {41, 38, A::ORGAN_FOOD_PIPE}},
      {Lang::key("Stomach"), {47, 63, A::ORGAN_STOMACH}},
      {Lang::key("Small intestine"), {40, 80, A::ORGAN_INTESTINES}},
      {Lang::key("Large intestine"), {30, 73, A::ORGAN_INTESTINES}}, END}},
    {6, 4, Lang::key("What happens to one bite?"),                                                           // K I
     Lang::key("Digestion starts in your mouth, before you swallow."),
     {{Lang::key("Teeth crush it"), NOWHERE}, {Lang::key("You swallow it"), NOWHERE},
      {Lang::key("Acid breaks it up"), NOWHERE}, {Lang::key("It goes into blood"), NOWHERE}, END, END}},
    {7, 4, Lang::key("A feather touches your fingertip."),                                                   // K
     Lang::key("You feel the touch when the message reaches your brain."),
     {{Lang::key("Fingertip"), {7, 107, NO_ART}},
      {Lang::key("Arm nerve"), {15, 72, NO_ART}},
      {Lang::key("Spinal cord"), {40, 42, A::ORGAN_SPINAL_CORD}},
      {Lang::key("Brain"), {40, 8, A::ORGAN_BRAIN}}, END, END}},
    {7, 5, Lang::key("Hot! A reflex in your spinal cord saves your hand."),                                  // C O
     Lang::key("Your hand is already moving when your brain feels it."),
     {{Lang::key("Skin feels heat"), NOWHERE}, {Lang::key("Nerve tells the cord"), NOWHERE},
      {Lang::key("Cord tells a muscle"), NOWHERE}, {Lang::key("Hand jumps back"), NOWHERE},
      {Lang::key("Brain feels pain"), NOWHERE}, END}},
    {8, 5, Lang::key("You look at a star. Follow the light."),                                               // I
     Lang::key("Your eyes catch the light, but your brain does the seeing."),
     {{Lang::key("Pupil"), NOWHERE}, {Lang::key("Lens"), NOWHERE}, {Lang::key("Retina"), NOWHERE},
      {Lang::key("Eye nerve"), NOWHERE}, {Lang::key("Brain"), NOWHERE}, END}},
    {8, 6, Lang::key("A bell rings. Follow the sound."),                                                     // K I
     Lang::key("The three ear bones are the smallest in your body."),
     {{Lang::key("Ear canal"), NOWHERE}, {Lang::key("Eardrum"), NOWHERE}, {Lang::key("Ear bones"), NOWHERE},
      {Lang::key("Cochlea"), NOWHERE}, {Lang::key("Hearing nerve"), NOWHERE}, {Lang::key("Brain"), NOWHERE}}},
    {9, 5, Lang::key("Follow the waste out of your blood."),                                                 // I
     Lang::key("Most of the water your kidneys filter goes back to your blood."),
     {{Lang::key("Heart"), {41, 49, A::ORGAN_HEART}},
      {Lang::key("Kidney"), {34, 67, A::ORGAN_KIDNEYS}},
      {Lang::key("Ureter"), {37, 80, NO_ART}},
      {Lang::key("Bladder"), {40, 92, A::ORGAN_BLADDER}},
      {Lang::key("Out as urine"), {40, 102, NO_ART}}, END}},
    {9, 5, Lang::key("Why do you get thirsty?"),                                                             // O i
     Lang::key("Thirst is your brain asking for water."),
     {{Lang::key("You sweat a lot"), NOWHERE}, {Lang::key("Blood gets saltier"), NOWHERE},
      {Lang::key("Brain notices"), NOWHERE}, {Lang::key("You feel thirsty"), NOWHERE},
      {Lang::key("You drink"), NOWHERE}, END}},
    {10, 4, Lang::key("A germ gets into a cut."),                                                            // K O
     Lang::key("Red and warm round a cut means blood is bringing help."),
     {{Lang::key("Germ gets in"), NOWHERE}, {Lang::key("Blood brings help"), NOWHERE},
      {Lang::key("White cells eat it"), NOWHERE}, {Lang::key("New skin grows"), NOWHERE}, END, END}},
    {10, 4, Lang::key("Your body meets a germ for the first time."),                                         // O c
     Lang::key("Next time, your body is ready much sooner."),
     {{Lang::key("New germ comes"), NOWHERE}, {Lang::key("White cells learn it"), NOWHERE},
      {Lang::key("Antibodies made"), NOWHERE}, {Lang::key("Germ is beaten"), NOWHERE}, END, END}},
    {10, 4, Lang::key("Lymph washes a germ away from a cut finger."),                                        // m c
     Lang::key("Lymph is a clear liquid. Its nodes filter germs out."),
     {{Lang::key("Finger"), {7, 107, NO_ART}},
      {Lang::key("Lymph tube"), {15, 72, NO_ART}},
      {Lang::key("Armpit node"), {25, 44, NO_ART}},
      {Lang::key("Back to the blood"), {37, 34, NO_ART}}, END, END}},
    {11, 4, Lang::key("A loud bang gives you a fright."),                                                    // K c
     Lang::key("When the fright is over, your heart slows down again."),
     {{Lang::key("Ears"), {49, 13, NO_ART}},
      {Lang::key("Brain"), {40, 6, A::ORGAN_BRAIN}},
      {Lang::key("Adrenal glands"), {34, 61, NO_ART}},
      {Lang::key("Heart beats fast"), {42, 50, A::ORGAN_HEART}}, END, END}},
    {11, 4, Lang::key("It is getting late."),                                                                // c i
     Lang::key("Bright light in the evening can keep you awake."),
     {{Lang::key("It gets dark"), NOWHERE}, {Lang::key("Eyes tell the brain"), NOWHERE},
      {Lang::key("Melatonin is made"), NOWHERE}, {Lang::key("You feel sleepy"), NOWHERE}, END, END}},
    {11, 4, Lang::key("You have eaten a sweet pear."),                                                       // K i
     Lang::key("Your cells burn the sugar for energy."),
     {{Lang::key("Sugar enters blood"), NOWHERE}, {Lang::key("Pancreas notices"), NOWHERE},
      {Lang::key("Insulin goes out"), NOWHERE}, {Lang::key("Cells take sugar in"), NOWHERE}, END, END}},
    {12, 5, Lang::key("You run. Oxygen goes to your leg."),                                                  // K
     Lang::key("Breathing brings it in, and blood takes it there."),
     {{Lang::key("Nose"), {40, 15, NO_ART}},
      {Lang::key("Air sacs"), {29, 55, A::ORGAN_LUNGS}},
      {Lang::key("Heart"), {42, 50, A::ORGAN_HEART}},
      {Lang::key("Leg artery"), {47, 92, NO_ART}},
      {Lang::key("Thigh muscle"), {51, 112, A::ORGAN_QUADRICEPS}}, END}},
    {12, 5, Lang::key("Lunch gives your calf its energy."),                                                  // K I
     Lang::key("Digestion takes the sugar out, and blood carries it."),
     {{Lang::key("Mouth"), {40, 19, NO_ART}},
      {Lang::key("Stomach"), {47, 63, A::ORGAN_STOMACH}},
      {Lang::key("Small intestine"), {40, 80, A::ORGAN_INTESTINES}},
      {Lang::key("Heart"), {42, 50, A::ORGAN_HEART}},
      {Lang::key("Calf muscle"), {52, 141, A::ORGAN_CALF}}, END}},
    {12, 5, Lang::key("You catch a ball."),
     Lang::key("Senses, nerves, muscles and bones, all in under a second."),
     {{Lang::key("Eyes see it"), NOWHERE}, {Lang::key("Brain makes a plan"), NOWHERE},
      {Lang::key("Nerves carry it"), NOWHERE}, {Lang::key("Muscles pull"), NOWHERE},
      {Lang::key("Bones move"), NOWHERE}, END}},
};
constexpr uint8_t JOURNEY_COUNT = sizeof(JOURNEYS) / sizeof(JOURNEYS[0]);

/* Level 1: which system does this? The wrong answers are other systems. */
struct Job {
    const char* ask;
    const char* fact;
    uint8_t system;
    uint16_t also;      // systems a player could argue for: never offered
};
inline constexpr Job JOBS[] = {
    {Lang::key("Which system holds you up?"),                                                                // O k
     Lang::key("Without bones you would be as floppy as a jellyfish."), BONES, in(MUSCLES)},
    {Lang::key("Which system pulls on your bones?"),                                                         // K O
     Lang::key("Muscles pull, bones move. Each needs the other."), MUSCLES, in(BONES)},
    {Lang::key("Which system brings in oxygen?"),                                                            // K
     Lang::key("Every part of you needs oxygen, every minute."), BREATHING, in(BLOOD)},
    {Lang::key("Which system carries things everywhere?"),                                                   // K
     Lang::key("Blood carries oxygen, food, waste and messages."), BLOOD, in(NERVES, HORMONES)},
    {Lang::key("Which system breaks up your lunch?"),                                                        // K I
     Lang::key("Food must be very small before blood can carry it."), DIGESTION, in(MUSCLES)},
    {Lang::key("Which system sends the fastest messages?"),                                                  // K C
     Lang::key("Some nerve messages go faster than any animal can run."), NERVES, in(HORMONES, SENSES)},
    {Lang::key("Which system tells you that soup is hot?"),                                                  // K
     Lang::key("Skin and tongue feel the heat and warn your brain."), SENSES, in(NERVES)},
    {Lang::key("Which system makes urine?"),                                                                 // I c
     Lang::key("Urine is waste and spare water from your blood."), WATER, 0},
    {Lang::key("Which system fights a cold?"),                                                               // c i
     Lang::key("Your defences can learn a germ and remember it."), DEFENCES, in(BLOOD, BREATHING)},
    {Lang::key("Which system uses glands to help you grow?"),                                                // K c
     Lang::key("Hormones are messages that travel in your blood."), HORMONES, in(DIGESTION, BONES)},
};
constexpr uint8_t JOB_COUNT = sizeof(JOBS) / sizeof(JOBS[0]);

/* Written questions: the first `need` options are right. An option is a
 * string, or in SYSTEMS_ROWS a system. */
struct Row {
    uint8_t level;
    uint8_t need;
    const char* text;
    const char* options[4];
    const char* fact;
};
inline constexpr Row ROWS[] = {
    {2, 2, Lang::key("Tap two jobs your bones do."),                                                         // K O
     {Lang::key("Guard soft parts"), Lang::key("Make blood cells"), Lang::key("Pump blood"), Lang::key("Taste food")},
     Lang::key("Bones are alive. They grow, they mend and they make blood.")},
    {3, 1, Lang::key("How does a muscle move a bone?"),                                                      // K O
     {Lang::key("It pulls"), Lang::key("It pushes"), Lang::key("It twists off"), Lang::key("It melts away")},
     Lang::key("Muscles can only pull, so many of them work in pairs.")},
    {3, 2, Lang::key("Tap two muscles that take turns."),                                                    // K O
     {Lang::key("Biceps"), Lang::key("Triceps"), Lang::key("Calf muscle"), Lang::key("Diaphragm")},
     Lang::key("Biceps bends your arm, triceps straightens it again.")},
    {4, 1, Lang::key("Which gas does your body need to get rid of?"),                                        // K I
     {Lang::key("Carbon dioxide"), Lang::key("Oxygen"), Lang::key("Nitrogen"), Lang::key("Helium")},
     Lang::key("Your cells make carbon dioxide, and you breathe it out.")},
    {5, 2, Lang::key("Tap two things your blood carries."),                                                  // K
     {Lang::key("Oxygen"), Lang::key("Sugar"), Lang::key("Sounds"), Lang::key("Thoughts")},
     Lang::key("Blood brings oxygen and sugar, and takes waste away.")},
    {6, 2, Lang::key("Tap two that help, but food never goes through."),                                     // K I
     {Lang::key("Liver"), Lang::key("Pancreas"), Lang::key("Stomach"), Lang::key("Small intestine")},
     Lang::key("They send their juices into the small intestine.")},
    {7, 2, Lang::key("Tap two parts that bones wrap round."),                                                // K O
     {Lang::key("Brain"), Lang::key("Spinal cord"), Lang::key("Calf muscle"), Lang::key("Biceps")},
     Lang::key("The skull guards your brain, the spine your spinal cord.")},
    {8, 1, Lang::key("Where does seeing happen in the end?"),                                                // M I
     {Lang::key("Brain"), Lang::key("Pupil"), Lang::key("Lens"), Lang::key("Eyelid")},
     Lang::key("The picture in your eye is upside down. Your brain understands it.")},
    {9, 2, Lang::key("Tap two more ways water leaves you."),                                                 // O i
     {Lang::key("Sweat"), Lang::key("Breath"), Lang::key("Thinking"), Lang::key("Guessing")},
     Lang::key("Breathe on a cold window: the fog is water from your lungs.")},
    {9, 1, Lang::key("Dark yellow urine often means you should..."),                                         // O c
     {Lang::key("Drink more"), Lang::key("Eat more"), Lang::key("Run more"), Lang::key("Sleep less")},
     Lang::key("When you are short of water, your kidneys save it.")},
    {10, 1, Lang::key("What safely teaches your body to know a germ?"),                                      // m c
     {Lang::key("Vaccine"), Lang::key("Plaster"), Lang::key("Warm bath"), Lang::key("Cough sweet")},
     Lang::key("A vaccine shows your body a germ without the illness.")},
    {10, 2, Lang::key("Tap two that keep germs out."),                                                       // O c
     {Lang::key("Skin"), Lang::key("Mucus"), Lang::key("Bones"), Lang::key("Thoughts")},
     Lang::key("Washing your hands with soap helps your skin do its job.")},
    {11, 1, Lang::key("What carries hormones round your body?"),                                             // K O
     {Lang::key("Your blood"), Lang::key("Your nerves"), Lang::key("Your breath"), Lang::key("Your skeleton")},
     Lang::key("Hormones are slower than nerves, but they reach everywhere.")},
    {11, 1, Lang::key("When do you make most growth hormone?"),                                              // i
     {Lang::key("As you sleep"), Lang::key("As you eat"), Lang::key("As you read"), Lang::key("As you sneeze")},
     Lang::key("Deep sleep is when most growth hormone is made.")},
};
constexpr uint8_t ROW_COUNT = sizeof(ROWS) / sizeof(ROWS[0]);

/* Level 12: which systems do this between them? */
struct Team {
    const char* text;
    const char* fact;
    uint8_t need;
    uint8_t systems[4];     // the first `need` are right
};
inline constexpr Team TEAMS[] = {
    {Lang::key("Tap two that bring oxygen to your legs."),                                                   // K
     Lang::key("Lungs take oxygen in, and blood carries it down."), 2, {BREATHING, BLOOD, DIGESTION, BONES}},
    {Lang::key("Tap two that send messages."),                                                               // K O
     Lang::key("Nerves are quick. Hormones are slower: they go by blood."), 2, {NERVES, HORMONES, BONES, WATER}},
    {Lang::key("Tap two that take away waste."),                                                             // K I
     Lang::key("Kidneys make urine, and lungs breathe out carbon dioxide."), 2, {WATER, BREATHING, BONES, NERVES}},
    {Lang::key("Tap two that turn an apple into energy for you."),                                           // K I
     Lang::key("Digestion takes the sugar out. Blood delivers it."), 2, {DIGESTION, BLOOD, BONES, SENSES}},
    {Lang::key("Tap two that close and clean a cut."),                                                       // K c
     Lang::key("Platelets close it, and white blood cells clean it."), 2, {BLOOD, DEFENCES, DIGESTION, WATER}},
    {Lang::key("Tap two that keep you standing."),                                                           // K O
     Lang::key("Bones hold you up, and muscles keep them in place."), 2, {BONES, MUSCLES, DIGESTION, DEFENCES}},
    {Lang::key("Tap three that help you catch a ball."),
     Lang::key("Eyes see it, nerves carry the plan, muscles do it."), 3, {SENSES, NERVES, MUSCLES, DIGESTION}},
    {Lang::key("Tap two that cool you after a run."),                                                        // O c
     Lang::key("Your skin sweats, and warm blood comes up to it."), 2, {SENSES, BLOOD, BONES, DIGESTION}},
    {Lang::key("Tap two that make your heart race in a fright."),                                            // K i
     Lang::key("Nerves call the adrenal glands, and adrenaline goes out."), 2, {NERVES, HORMONES, DIGESTION, BONES}},
    {Lang::key("Tap two that keep the water in you right."),                                                 // O i
     Lang::key("A hormone tells your kidneys how much water to keep."), 2, {WATER, HORMONES, BONES, MUSCLES}},
};
constexpr uint8_t TEAM_COUNT = sizeof(TEAMS) / sizeof(TEAMS[0]);

enum class Kind : uint8_t { Pick, Order, Next };

struct Question {
    Kind kind;
    const char* text;
    const char* about;      // what a %s in the text is: a part, a system
    const char* fact;
    /* As shown, shuffled. For Next they are the names of the four places. */
    const char* option[4];
    Spot spot[4];           // where they are: for Next, and an Order with places
    /* Order: when it is tapped, from 0. Pick and Next: 0 is right. */
    uint8_t rank[4];
    uint8_t need;           // right taps to finish
    uint8_t system;         // drawn over the body, NO_SYSTEM for none
    uint8_t after;          // the system once it is answered
    Spot lit;               // the part it is about: lit from the start, or once
    bool litFirst;          // it is answered
    bool odd;               // the one that is not in the system
    uint8_t journey;        // Next: which way, and the step it has reached
    uint8_t reached;
};
constexpr uint8_t WRONG = 0xFF;
/* Whether what travels may go round the whole way: never while it is being put
 * in order, which that would show. */
inline bool mayGoRound(const Question& q, bool answered) { return answered || q.kind == Kind::Pick; }

namespace detail {
inline uint32_t stir(uint32_t& s) {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}
inline bool mapped(const Journey& j) { return somewhere(j.steps[0].spot); }
inline uint8_t orders(const Journey& j) { return static_cast<uint8_t>(j.count - 3); }
inline uint8_t nexts(const Journey& j) { return mapped(j) ? static_cast<uint8_t>(j.count - 1) : 0; }

inline void put(Question& q, uint8_t i, const char* name, uint8_t rank, const Spot& spot = NOWHERE) {
    q.option[i] = name;
    q.rank[i] = rank;
    q.spot[i] = spot;
}
inline void shuffle(Question& q, uint32_t& s) {
    for (uint8_t i = 3; i > 0; --i) {
        const uint8_t j = static_cast<uint8_t>((stir(s) >> 8) % (i + 1));
        const char* name = q.option[i];
        const uint8_t rank = q.rank[i];
        const Spot spot = q.spot[i];
        put(q, i, q.option[j], q.rank[j], q.spot[j]);
        put(q, j, name, rank, spot);
    }
}
/* Four systems, `right` first, none of the others in `barred`. */
inline void systems(Question& q, uint8_t right, uint16_t barred, uint32_t& s) {
    put(q, 0, systemName(right), 0);
    barred = static_cast<uint16_t>(barred | in(right));
    for (uint8_t i = 1; i < 4;) {
        const uint8_t other = static_cast<uint8_t>((stir(s) >> 8) % SYSTEM_COUNT);
        if (barred & in(other)) continue;
        barred = static_cast<uint16_t>(barred | in(other));
        put(q, i++, systemName(other), WRONG);
    }
}
/* `n` parts of `system`, not `skip`, from place `i` on. */
inline void partsOf(Question& q, uint8_t i, uint8_t n, uint8_t system, uint8_t skip, uint8_t rank, uint32_t& s) {
    uint8_t pool[PART_COUNT];
    uint8_t size = 0;
    for (uint8_t p = 0; p < PART_COUNT; ++p) {
        if (PARTS[p].system == system && p != skip) pool[size++] = p;
    }
    while (n-- > 0 && size > 0) {
        const uint8_t k = static_cast<uint8_t>((stir(s) >> 8) % size);
        put(q, i++, PARTS[pool[k]].name, rank);
        pool[k] = pool[--size];
    }
}
}   // namespace detail

inline uint8_t partCount(uint8_t system) {
    uint8_t n = 0;
    for (const Part& p : PARTS) n = static_cast<uint8_t>(n + (p.system == system));
    return n;
}

/* Question `item` of `level`, or with `item` past the last, how many there
 * are: the one place that says what a level is made of. */
inline uint16_t build(uint8_t level, uint16_t item, uint32_t seed, Question& q) {
    level = clampLevel(level);
    uint32_t s = seed == 0 ? 0x2545F491u : seed;
    const uint8_t system = systemOf(level);
    uint16_t n = 0;
    q = Question{};
    q.need = 1;
    q.kind = Kind::Pick;
    q.lit = NOWHERE;
    q.system = q.after = system;

    if (level == 1) {
        if (item < n + JOB_COUNT) {
            const Job& j = JOBS[item - n];
            q.text = j.ask;
            q.fact = j.fact;
            q.after = j.system;
            detail::systems(q, j.system, j.also, s);
            detail::shuffle(q, s);
            return item;
        }
        n = static_cast<uint16_t>(n + JOB_COUNT);
        for (uint8_t p = 0; p < PART_COUNT; ++p) {
            if (!somewhere(PARTS[p].spot) || n++ != item) continue;
            /* Named, because a dot on the figure could be many things. */
            q.text = Lang::key("%s: part of which system?");
            q.about = PARTS[p].name;
            q.fact = PARTS[p].fact;
            q.lit = PARTS[p].spot;
            q.litFirst = true;
            q.after = PARTS[p].system;
            detail::systems(q, PARTS[p].system, PARTS[p].fits, s);
            detail::shuffle(q, s);
            return item;
        }
        return n;
    }

    if (system != NO_SYSTEM) {
        /* The part for a job, and the odd one out: one each a part. */
        for (uint8_t p = 0; p < PART_COUNT; ++p) {
            if (PARTS[p].system != system) continue;
            if (n++ == item) {
                q.text = PARTS[p].ask;
                q.fact = PARTS[p].fact;
                q.lit = PARTS[p].spot;
                detail::put(q, 0, PARTS[p].name, 0);
                detail::partsOf(q, 1, 3, system, p, WRONG, s);
                detail::shuffle(q, s);
                return item;
            }
        }
        const uint8_t odd = 3;
        if (item < n + odd) {
            uint8_t p;
            do {
                p = static_cast<uint8_t>((detail::stir(s) >> 8) % PART_COUNT);
            } while (PARTS[p].fits & in(system));
            q.text = Lang::key("%s: which one is not in this system?");
            q.about = systemName(system);
            q.odd = true;
            q.fact = PARTS[p].fact;
            q.after = PARTS[p].system;
            q.lit = PARTS[p].spot;
            detail::put(q, 0, PARTS[p].name, 0);
            detail::partsOf(q, 1, 3, system, PART_COUNT, WRONG, s);
            detail::shuffle(q, s);
            return item;
        }
        n = static_cast<uint16_t>(n + odd);
    }

    for (uint8_t ji = 0; ji < JOURNEY_COUNT; ++ji) {
        const Journey& j = JOURNEYS[ji];
        if (j.level != level) continue;
        q.text = j.text;
        q.fact = j.fact;
        q.journey = ji;
        if (item < n + detail::orders(j)) {
            const uint8_t from = static_cast<uint8_t>(item - n);
            q.kind = Kind::Order;
            q.need = 4;
            for (uint8_t i = 0; i < 4; ++i) detail::put(q, i, j.steps[from + i].name, i, j.steps[from + i].spot);
            detail::shuffle(q, s);
            return item;
        }
        n = static_cast<uint16_t>(n + detail::orders(j));
        if (item < n + detail::nexts(j)) {
            const uint8_t at = static_cast<uint8_t>(item - n);
            q.kind = Kind::Next;
            q.reached = at;
            detail::put(q, 0, j.steps[at + 1].name, 0, j.steps[at + 1].spot);
            /* The other places of the way, nearest in it first; a way of
             * four has only two, and a place off it stands in. */
            uint8_t i = 1;
            for (uint8_t d = 2; d < STEPS_MAX && i < 4; ++d) {
                if (at + d < j.count) {
                    detail::put(q, i++, j.steps[at + d].name, WRONG, j.steps[at + d].spot);
                }
                if (i < 4 && at + 1 >= d) {
                    const Step& back = j.steps[at + 1 - d];
                    detail::put(q, i++, back.name, WRONG, back.spot);
                }
            }
            if (i < 4) {
                static constexpr Step OFF_THE_WAY = {Lang::key("Knee"), {31, 128, NO_ART}};
                detail::put(q, i, OFF_THE_WAY.name, WRONG, OFF_THE_WAY.spot);
            }
            detail::shuffle(q, s);
            return item;
        }
        n = static_cast<uint16_t>(n + detail::nexts(j));
    }

    for (const Row& r : ROWS) {
        if (r.level != level || n++ != item) continue;
        q.text = r.text;
        q.fact = r.fact;
        q.need = r.need;
        for (uint8_t i = 0; i < 4; ++i) detail::put(q, i, r.options[i], i < r.need ? 0 : WRONG);
        detail::shuffle(q, s);
        return item;
    }

    if (level == LEVEL_COUNT) {
        if (item < n + TEAM_COUNT) {
            const Team& t = TEAMS[item - n];
            q.text = t.text;
            q.fact = t.fact;
            q.need = t.need;
            q.after = t.systems[0];
            for (uint8_t i = 0; i < 4; ++i) {
                detail::put(q, i, systemName(t.systems[i]), i < t.need ? 0 : WRONG);
            }
            detail::shuffle(q, s);
            return item;
        }
        n = static_cast<uint16_t>(n + TEAM_COUNT);
    }
    return n;
}

inline uint16_t poolSize(uint8_t level) {
    Question q;
    return build(level, 0xFFFF, 1, q);
}
inline void make(uint8_t level, uint16_t item, uint32_t seed, Question& q) { build(level, item, seed, q); }

}   // namespace BodySystemsCourse
