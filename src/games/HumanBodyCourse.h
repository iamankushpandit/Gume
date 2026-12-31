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

/* WHAT HUMAN BODY TEACHES -- THE WHOLE COURSE, LEVEL BY LEVEL.
 *
 * A player who climbs every level should come away understanding their
 * body, not a handful of facts about it. The ladder goes from what you can
 * see and feel to what goes on inside, each level leaning on the last:
 *
 *   1  Your senses        the five senses and the part each one uses
 *   2  What organs do     what an organ is; the job of every main organ
 *   3  Where organs are   the same organs placed in the body: head, chest,
 *                         belly, back
 *   4  Bones by name      the skeleton's sixteen main bones, found on it,
 *                         and the counts: 206 bones, 24 ribs, the longest
 *                         and the smallest
 *   5  What bones do      what each bone is for, the four kinds of bone,
 *                         marrow, calcium, how a break mends
 *   6  Muscles and moving muscles pull, never push; tendons, ligaments and
 *                         joints; brain to nerve to muscle to bone
 *   7  Breathing          air in step by step, the diaphragm, air sacs,
 *                         oxygen in and carbon dioxide out
 *   8  Heart and blood    the heart's four chambers and valves, arteries,
 *                         veins and capillaries, what blood is made of
 *   9  Food and teeth     digestion step by step, saliva, stomach juice,
 *                         bile, the intestines; the kinds of teeth, enamel
 *  10  Brain and nerves   nerves and the spinal cord, reflexes, balance;
 *                         how seeing, hearing and feeling reach the brain
 *  11  Skin, hair, growing  the skin's layers and jobs, hair and nails,
 *                         healing, growth plates, first and second teeth
 *  12  Staying healthy    food, water, sleep, exercise, washing, teeth --
 *                         and the amazing facts
 *
 * Five kinds of question, so that a level is never twenty of the same:
 *
 *  - WRITTEN: a question with four answers, or two for true or false.
 *  - WHERE IS IT: generated from PARTS. The body outline lights one part
 *    and the player names it; the wrong answers are the three parts of the
 *    same kind nearest it in the body, the ones it is mixed up with.
 *  - WHAT IS ITS JOB, and WHICH PART DOES THIS JOB: generated from each
 *    part's `job`, both ways round; wrong answers are the neighbours' jobs.
 *  - STEPS IN ORDER: generated from JOURNEYS -- air, blood, food, a move,
 *    light, sound, a touch -- asked as "what comes after" and "what comes
 *    just before".
 *
 * Every question carries a fact: one or two lines saying WHY, shown after
 * any answer, right or wrong, so a wrong answer still teaches.
 *
 * Every question is option 0 right, so the table cannot say a wrong thing
 * by a transposed index; the game shuffles the buttons. Every sentence fits
 * the screen: a question within three lines of 25 characters, an option
 * within 16, a fact within two lines of 36. The words are for young players:
 * no word for an age group anywhere.
 * test/host/humanbody_course_test.cpp checks all of it, every level's size
 * and that every generated answer is right.
 *
 * Pure C++, no Arduino. Randomness comes in as a number. */
namespace HumanBodyCourse {

constexpr uint8_t LEVEL_COUNT = 12;

constexpr const char* LEVEL_NAMES[LEVEL_COUNT] = {
    Lang::key("Your senses"),    Lang::key("What organs do"),   Lang::key("Where organs are"),   Lang::key("Bones by name"),
    Lang::key("What bones do"),  Lang::key("Muscles, moving"),  Lang::key("Breathing"),          Lang::key("Heart and blood"),
    Lang::key("Food and teeth"), Lang::key("Brain and nerves"), Lang::key("Skin, hair, growing"), Lang::key("Staying healthy"),
};

inline uint8_t clampLevel(uint8_t level) {
    return level == 0 ? 1 : (level > LEVEL_COUNT ? LEVEL_COUNT : level);
}
inline const char* levelName(uint8_t level) { return LEVEL_NAMES[clampLevel(level) - 1]; }

/* The English line's budget, which the host test holds; a buffer for the
 * line as drawn takes LEVEL_LINE_ROOM, because a translation may take three
 * times the bytes. */
constexpr uint8_t LEVEL_LINE_MAX = 30;
constexpr size_t LEVEL_LINE_ROOM = 3 * LEVEL_LINE_MAX;
inline int levelLine(uint8_t level, char* out, size_t len, Lang::Words tr = Lang::asIs) {
    return snprintf(out, len, tr("Level %u: %s"), static_cast<unsigned>(clampLevel(level)),
                    tr(levelName(level)));
}

/* The parts the body outline can light. The game draws each one
 * (HumanBodyGame.cpp, drawPart() and drawBone()). */
enum Part : uint8_t {
    NONE = 0,
    BRAIN, EYES, EARS, NOSE, TONGUE, SKIN,
    HEART, LUNGS, WINDPIPE, FOOD_PIPE, STOMACH, LIVER, KIDNEYS, INTESTINES, BLADDER, SPINAL_CORD,
    /* The skeleton, top to bottom. HumanBodyGame.cpp draws every one of
     * these at once on the bones levels (drawBone()), the lit one in orange. */
    SKULL, JAWBONE, COLLARBONE, SHOULDER_BLADE, BREASTBONE, RIBS, SPINE, HUMERUS,
    FOREARM, PELVIS, HAND, FEMUR, KNEECAP, SHIN, FIBULA, FOOT,
    BICEPS, DIAPHRAGM, QUADRICEPS, CALF, SHOULDER, ELBOW, HIP, KNEE, ANKLE,
    PART_COUNT
};

/* What kind of part, so a question about one offers only its own kind. */
enum Kind : uint8_t { SENSE, ORGAN, BONE, MOVER };

struct PartInfo {
    const char* name;
    uint8_t kind;
    uint8_t y;          // how far down the body, for "nearest"
    const char* job;    // its job as a short verb phrase, or nullptr
    const char* fact;   // why: what it does and how
};

inline constexpr PartInfo PARTS[PART_COUNT] = {
    {"", SENSE, 0, nullptr, ""},
    {Lang::key("Brain"), ORGAN, 15, Lang::key("Run your body"), Lang::key("Your brain thinks, feels and tells every part of you what to do.")},
    {Lang::key("Eyes"), SENSE, 20, Lang::key("See"), Lang::key("Your eyes take in light, and your brain turns it into pictures.")},
    {Lang::key("Ears"), SENSE, 21, Lang::key("Hear"), Lang::key("Your ears catch sounds. Deep inside, they help you balance too.")},
    {Lang::key("Nose"), SENSE, 23, Lang::key("Smell"), Lang::key("Your nose smells, and it warms and cleans the air you breathe.")},
    {Lang::key("Tongue"), SENSE, 28, Lang::key("Taste"), Lang::key("Your tongue tastes sweet, salty, sour and bitter things.")},
    {Lang::key("Skin"), SENSE, 100, Lang::key("Feel touch"), Lang::key("Skin is your biggest organ. It feels touch and keeps germs out.")},
    {Lang::key("Heart"), ORGAN, 59, Lang::key("Pump blood"), Lang::key("Your heart is a muscle that pumps blood all round your body.")},
    {Lang::key("Lungs"), ORGAN, 60, Lang::key("Breathe air"), Lang::key("Your lungs take in air and pass its oxygen into your blood.")},
    {Lang::key("Windpipe"), ORGAN, 40, Lang::key("Carry air"), Lang::key("Your windpipe carries air from your nose and mouth to your lungs.")},
    {Lang::key("Food pipe"), ORGAN, 50, Lang::key("Carry food down"), Lang::key("Your food pipe squeezes each mouthful down to your stomach.")},
    {Lang::key("Stomach"), ORGAN, 80, Lang::key("Mash food"), Lang::key("Your stomach churns food with strong juices into a thick soup.")},
    {Lang::key("Liver"), ORGAN, 77, Lang::key("Make bile"), Lang::key("Your liver makes bile for digesting fat, and cleans your blood.")},
    {Lang::key("Kidneys"), ORGAN, 91, Lang::key("Make urine"), Lang::key("Your two kidneys clean your blood and make urine from the waste.")},
    {Lang::key("Intestines"), ORGAN, 98, Lang::key("Soak up food"), Lang::key("Your intestines take the goodness out of food as it passes.")},
    {Lang::key("Bladder"), ORGAN, 113, Lang::key("Hold urine"), Lang::key("Your bladder holds urine until you go to the toilet.")},
    {Lang::key("Spinal cord"), ORGAN, 70, Lang::key("Carry messages"), Lang::key("Your spinal cord carries messages between brain and body.")},
    {Lang::key("Skull"), BONE, 18, Lang::key("Guard your brain"), Lang::key("Your skull is a helmet of bone that keeps your brain safe.")},
    {Lang::key("Jawbone"), BONE, 28, Lang::key("Chew and talk"), Lang::key("Your jawbone, the mandible, moves to let you chew and talk.")},
    {Lang::key("Collarbone"), BONE, 41, Lang::key("Brace shoulders"), Lang::key("Your collarbone, the clavicle, holds your shoulder out wide.")},
    {Lang::key("Shoulder blade"), BONE, 50, nullptr, Lang::key("Your shoulder blade, the scapula, is a flat bone on your back.")},
    {Lang::key("Breastbone"), BONE, 58, Lang::key("Join the ribs"), Lang::key("Your breastbone, the sternum, holds the front ends of your ribs.")},
    {Lang::key("Ribs"), BONE, 61, Lang::key("Guard your lungs"), Lang::key("Your ribs make a cage that guards your heart and lungs.")},
    {Lang::key("Spine"), BONE, 75, Lang::key("Hold you upright"), Lang::key("Your spine is a stack of small bones that holds you upright.")},
    {Lang::key("Upper arm bone"), BONE, 62, nullptr, Lang::key("Your upper arm bone is called the humerus.")},
    {Lang::key("Forearm bones"), BONE, 100, nullptr, Lang::key("Your forearm has two bones side by side: the radius and ulna.")},
    {Lang::key("Pelvis"), BONE, 109, Lang::key("Join legs on"), Lang::key("Your pelvis is a ring of bone. Your legs join on to it.")},
    {Lang::key("Hand bones"), BONE, 128, Lang::key("Let fingers grip"), Lang::key("Your hands have lots of small bones, so fingers can bend and grip.")},
    {Lang::key("Femur"), BONE, 133, Lang::key("Bear your weight"), Lang::key("Your femur, in your thigh, is the longest bone in your body.")},
    {Lang::key("Kneecap"), BONE, 152, Lang::key("Shield your knee"), Lang::key("Your kneecap, the patella, is a small bone that guards your knee.")},
    {Lang::key("Shin bone"), BONE, 170, nullptr, Lang::key("Your shin bone, the tibia, carries your weight down to your foot.")},
    {Lang::key("Calf bone"), BONE, 172, nullptr, Lang::key("Your calf bone, the fibula, is the thin bone beside your shin bone.")},
    {Lang::key("Foot bones"), BONE, 190, Lang::key("Help you walk"), Lang::key("Each foot has 26 bones that work together like a springy arch.")},
    {Lang::key("Biceps"), MOVER, 61, Lang::key("Bend your arm"), Lang::key("Your biceps muscle pulls on a bone to bend your arm.")},
    {Lang::key("Diaphragm"), MOVER, 75, Lang::key("Help you breathe"), Lang::key("Your diaphragm pulls down under your lungs, and air rushes in.")},
    {Lang::key("Quadriceps"), MOVER, 133, Lang::key("Straighten leg"), Lang::key("Your quadriceps, on the front of your thigh, straighten your knee.")},
    {Lang::key("Calf muscle"), MOVER, 168, Lang::key("Lift your heel"), Lang::key("Your calf muscle lifts your heel, so you can walk, run and jump.")},
    {Lang::key("Shoulder"), MOVER, 45, nullptr, Lang::key("Your shoulder is a ball and socket joint: it swings all round.")},
    {Lang::key("Elbow"), MOVER, 82, nullptr, Lang::key("Your elbow is a hinge joint. It bends one way, like a door.")},
    {Lang::key("Hip"), MOVER, 114, nullptr, Lang::key("Your hip is a ball and socket joint that carries your weight.")},
    {Lang::key("Knee"), MOVER, 152, nullptr, Lang::key("Your knee is a hinge joint, and the biggest joint you have.")},
    {Lang::key("Ankle"), MOVER, 186, nullptr, Lang::key("Your ankle lets your foot point up and down as you walk.")},
};

/* One written question. options[0] is the answer; a true-or-false question
 * leaves options[2] and options[3] empty. `part` is lit once it is answered. */
struct Row {
    uint8_t level;
    uint8_t part;
    const char* question;
    const char* options[4];
    const char* fact;
};

constexpr const char* T = Lang::key("True");
constexpr const char* F = Lang::key("False");

inline constexpr Row ROWS[] = {
    // ---- 1. Your senses ----
    {1, EYES, Lang::key("Which sense do your eyes give you?"), {Lang::key("Sight"), Lang::key("Hearing"), Lang::key("Smell"), Lang::key("Taste")},
     Lang::key("The five main senses: sight, hearing, smell, taste and touch.")},
    {1, EARS, Lang::key("Which part of you do you hear with?"), {Lang::key("Ears"), Lang::key("Eyes"), Lang::key("Nose"), Lang::key("Tongue")},
     Lang::key("Sound makes your eardrum, deep in your ear, shake very fast.")},
    {1, NOSE, Lang::key("What do you smell with?"), {Lang::key("Nose"), Lang::key("Ears"), Lang::key("Eyes"), Lang::key("Skin")},
     Lang::key("Your nose can tell apart thousands of different smells.")},
    {1, TONGUE, Lang::key("What do you taste with?"), {Lang::key("Tongue"), Lang::key("Nose"), Lang::key("Ears"), Lang::key("Eyes")},
     Lang::key("Your tongue is covered in thousands of tiny taste buds.")},
    {1, SKIN, Lang::key("Which sense does your skin give you?"), {Lang::key("Touch"), Lang::key("Sight"), Lang::key("Smell"), Lang::key("Hearing")},
     Lang::key("Skin feels hot, cold, soft, rough, and when something hurts.")},
    {1, NONE, Lang::key("How many main senses do people have?"), {Lang::key("Five"), Lang::key("Three"), Lang::key("Seven"), Lang::key("Ten")},
     Lang::key("Sight, hearing, smell, taste and touch are the five main senses.")},
    {1, NOSE, Lang::key("Why does food taste dull when you have a cold?"),
     {Lang::key("Nose is blocked"), Lang::key("Tongue is asleep"), Lang::key("Ears are full"), Lang::key("Eyes are shut")},
     Lang::key("Much of what we call taste is really smell, from your nose.")},
    {1, EYES, Lang::key("Which part of your eye lets the light in?"),
     {Lang::key("The pupil"), Lang::key("The eyelash"), Lang::key("The eyebrow"), Lang::key("The eyelid")},
     Lang::key("Your pupil is the black dot. It grows bigger in the dark.")},
    {1, EARS, Lang::key("Which part of you helps you keep your balance?"),
     {Lang::key("Inner ear"), Lang::key("Nose"), Lang::key("Tongue"), Lang::key("Elbow")},
     Lang::key("Liquid in your inner ear tells your brain which way is up.")},
    {1, BRAIN, Lang::key("What carries messages from your senses to your brain?"),
     {Lang::key("Nerves"), Lang::key("Bones"), Lang::key("Hair"), Lang::key("Muscles")},
     Lang::key("Nerves are like wires that carry messages very fast.")},
    {1, EYES, Lang::key("What sweeps dust away from your eyes?"), {Lang::key("Eyelashes"), Lang::key("Teeth"), Lang::key("Nails"), Lang::key("Ears")},
     Lang::key("Blinking and your eyelashes keep dust out of your eyes.")},

    // ---- 2. What organs do ----
    {2, HEART, Lang::key("What is an organ?"),
     {Lang::key("Part with a job"), Lang::key("A kind of bone"), Lang::key("A blood cell"), Lang::key("A kind of food")},
     Lang::key("An organ is a body part with a special job, like your heart.")},
    {2, LIVER, Lang::key("Which is the biggest organ inside you?"), {Lang::key("Liver"), Lang::key("Heart"), Lang::key("Stomach"), Lang::key("Brain")},
     Lang::key("Your liver is the biggest organ inside you, with hundreds of jobs.")},
    {2, SKIN, Lang::key("Which is your body's biggest organ of all?"), {Lang::key("Skin"), Lang::key("Liver"), Lang::key("Heart"), Lang::key("Lungs")},
     Lang::key("Skin covers all of you, and new skin grows all the time.")},
    {2, BRAIN, Lang::key("Which organ uses about a fifth of your energy?"),
     {Lang::key("Brain"), Lang::key("Bladder"), Lang::key("Skin"), Lang::key("Kidneys")},
     Lang::key("Your brain is small, but it uses about a fifth of your energy.")},
    {2, HEART, Lang::key("Your heart sits in your chest, tipped to which side?"),
     {Lang::key("The left"), Lang::key("The right"), Lang::key("The back"), Lang::key("The top")},
     Lang::key("Your heart is near the middle of your chest, tipped to the left.")},
    {2, HEART, Lang::key("About how big is your heart?"), {Lang::key("Your fist"), Lang::key("Your head"), Lang::key("A pea"), Lang::key("A melon")},
     Lang::key("Your heart is about the size of your fist, and grows as you do.")},
    {2, LUNGS, Lang::key("How many lungs do you have?"), {Lang::key("Two"), Lang::key("One"), Lang::key("Three"), Lang::key("Four")},
     Lang::key("Your left lung is a little smaller, to make room for your heart.")},
    {2, KIDNEYS, Lang::key("How many kidneys do most people have?"), {Lang::key("Two"), Lang::key("One"), Lang::key("Four"), Lang::key("Six")},
     Lang::key("One healthy kidney can do the work of two if it has to.")},
    {2, NONE, Lang::key("What do all your organs need to work?"),
     {Lang::key("Oxygen and food"), Lang::key("Only water"), Lang::key("Sunlight"), Lang::key("Nothing")},
     Lang::key("Your blood brings every organ oxygen and goodness from food.")},

    // ---- 3. Where organs are ----
    {3, BRAIN, Lang::key("Which organ is inside your head?"), {Lang::key("Brain"), Lang::key("Heart"), Lang::key("Liver"), Lang::key("Stomach")},
     Lang::key("Your brain sits safe inside your skull, cushioned by liquid.")},
    {3, LUNGS, Lang::key("Which organs fill most of your chest?"), {Lang::key("Lungs"), Lang::key("Kidneys"), Lang::key("Intestines"), Lang::key("Bladder")},
     Lang::key("Your two lungs fill most of your chest, round your heart.")},
    {3, KIDNEYS, Lang::key("Where are your kidneys?"),
     {Lang::key("In your back"), Lang::key("In your head"), Lang::key("In your neck"), Lang::key("In your legs")},
     Lang::key("Your kidneys sit towards your back, just under your ribs.")},
    {3, STOMACH, Lang::key("Where is your stomach?"),
     {Lang::key("Under your ribs"), Lang::key("In your neck"), Lang::key("In your head"), Lang::key("In your knee")},
     Lang::key("Your stomach is higher than you might think: under your ribs.")},
    {3, LIVER, Lang::key("Which organ is under your ribs on the right?"), {Lang::key("Liver"), Lang::key("Heart"), Lang::key("Bladder"), Lang::key("Brain")},
     Lang::key("Your liver is tucked under your ribs on your right side.")},
    {3, FOOD_PIPE, Lang::key("Which tube takes food from your mouth to your stomach?"),
     {Lang::key("Food pipe"), Lang::key("Windpipe"), Lang::key("Vein"), Lang::key("Tendon")},
     Lang::key("Your food pipe sits just behind your windpipe, in your neck.")},
    {3, BLADDER, Lang::key("Which organ sits lowest in your belly?"), {Lang::key("Bladder"), Lang::key("Heart"), Lang::key("Lungs"), Lang::key("Brain")},
     Lang::key("Your bladder sits low down at the front, inside your pelvis.")},
    {3, WINDPIPE, Lang::key("Where is your windpipe?"),
     {Lang::key("In your neck"), Lang::key("In your belly"), Lang::key("In your arm"), Lang::key("In your leg")},
     Lang::key("You can feel the rings of your windpipe at the front of your neck.")},
    {3, HEART, Lang::key("Your heart and lungs are in your...?"), {Lang::key("Chest"), Lang::key("Belly"), Lang::key("Head"), Lang::key("Neck")},
     Lang::key("Your chest holds your heart and lungs, safe inside your ribs.")},
    {3, INTESTINES, Lang::key("Your intestines are in your...?"), {Lang::key("Belly"), Lang::key("Chest"), Lang::key("Head"), Lang::key("Neck")},
     Lang::key("Your belly is the home of your intestines, coiled up tight.")},
    {3, SPINAL_CORD, Lang::key("Where is your spinal cord?"),
     {Lang::key("Inside the spine"), Lang::key("In your stomach"), Lang::key("In your arm"), Lang::key("Under your nails")},
     Lang::key("Your spinal cord runs down a tunnel through the bones of your spine.")},

    // ---- 4. Bones by name ----
    {4, NONE, Lang::key("About how many bones are in a full-grown body?"), {Lang::key("206"), Lang::key("26"), Lang::key("2,060"), Lang::key("60")},
     Lang::key("You were born with about 300 bones. Some join up as you grow.")},
    {4, FEMUR, Lang::key("Which is the longest bone in your body?"),
     {Lang::key("Femur"), Lang::key("Rib"), Lang::key("Kneecap"), Lang::key("Jawbone")},
     Lang::key("Your femur, in your thigh, is one of your strongest bones too.")},
    {4, EARS, Lang::key("Where is the smallest bone in your body?"),
     {Lang::key("In your ear"), Lang::key("In your toe"), Lang::key("In your nose"), Lang::key("In your finger")},
     Lang::key("The stirrup bone in your ear is smaller than a grain of rice.")},
    {4, EARS, Lang::key("What is the smallest bone called?"),
     {Lang::key("Stirrup"), Lang::key("Kneecap"), Lang::key("Jawbone"), Lang::key("Rib")},
     Lang::key("The stirrup, deep in your ear, helps pass sounds to your brain.")},
    {4, RIBS, Lang::key("How many ribs do you have?"), {Lang::key("24"), Lang::key("12"), Lang::key("6"), Lang::key("100")},
     Lang::key("You have 24 ribs, 12 on each side, round your heart and lungs.")},
    {4, SPINE, Lang::key("What are the bones of your spine called?"),
     {Lang::key("Vertebrae"), Lang::key("Ribs"), Lang::key("Knuckles"), Lang::key("Kneecaps")},
     Lang::key("Your spine has 33 vertebrae, stacked like a tower of rings.")},
    {4, HAND, Lang::key("How many bones are in each of your hands?"), {Lang::key("27"), Lang::key("5"), Lang::key("10"), Lang::key("100")},
     Lang::key("More than a quarter of all your bones are in your hands.")},
    {4, FOOT, Lang::key("Where are more than half of your bones?"),
     {Lang::key("Hands and feet"), Lang::key("Your head"), Lang::key("Your back"), Lang::key("Your chest")},
     Lang::key("Your hands and feet hold 106 of your 206 bones.")},
    {4, SHIN, Lang::key("Which bone is at the front of your lower leg?"),
     {Lang::key("Shin bone"), Lang::key("Femur"), Lang::key("Kneecap"), Lang::key("Collarbone")},
     Lang::key("Your shin bone is just under the skin, so a knock there hurts.")},
    {4, COLLARBONE, Lang::key("Which bone runs from your neck to your shoulder?"),
     {Lang::key("Collarbone"), Lang::key("Shin bone"), Lang::key("Femur"), Lang::key("Kneecap")},
     Lang::key("Your collarbone is one of the bones most often broken in a fall.")},
    {4, KNEECAP, Lang::key("What is another name for your kneecap?"), {Lang::key("Patella"), Lang::key("Femur"), Lang::key("Tibia"), Lang::key("Ulna")},
     Lang::key("Your patella sits in front of your knee joint like a shield.")},
    {4, FOREARM, Lang::key("What are the two bones of your forearm?"),
     {Lang::key("Radius and ulna"), Lang::key("Tibia and fibula"), Lang::key("Ribs and spine"), Lang::key("Skull and jaw")},
     Lang::key("The radius is on the thumb side, the ulna on the little finger side.")},
    {4, SHIN, Lang::key("What are the two bones of your lower leg?"),
     {Lang::key("Tibia and fibula"), Lang::key("Radius and ulna"), Lang::key("Ribs and spine"), Lang::key("Skull and jaw")},
     Lang::key("The tibia is the thick shin bone; the fibula is the thin one.")},

    // ---- 5. What bones do ----
    {5, SPINE, Lang::key("What is your spine made of?"),
     {Lang::key("Many small bones"), Lang::key("One long bone"), Lang::key("Soft muscle"), Lang::key("Skin")},
     Lang::key("Soft pads between the bones let you bend over and twist.")},
    {5, FEMUR, Lang::key("What is inside many of your bones?"), {Lang::key("Marrow"), Lang::key("Air"), Lang::key("Sand"), Lang::key("Water")},
     Lang::key("Soft marrow inside bones makes new blood cells every day.")},
    {5, FEMUR, Lang::key("Which food helps keep your bones strong?"),
     {Lang::key("Milk and cheese"), Lang::key("Sweets"), Lang::key("Fizzy drinks"), Lang::key("Candy floss")},
     Lang::key("Calcium in milk, cheese and green leaves builds strong bones.")},
    {5, SPINE, Lang::key("What is your skeleton for?"),
     {Lang::key("Holding you up"), Lang::key("Digesting food"), Lang::key("Seeing"), Lang::key("Smelling")},
     Lang::key("Your skeleton holds you up, keeps you safe and lets you move.")},
    {5, FEMUR, Lang::key("True or false: your bones are alive."), {T, F, "", ""},
     Lang::key("Bones are alive: they grow, and they can mend when they break.")},
    {5, SKULL, Lang::key("What kind of bones make up your skull?"),
     {Lang::key("Flat bones"), Lang::key("Long bones"), Lang::key("Short bones"), Lang::key("Soft bones")},
     Lang::key("Flat bones, like your skull and ribs, protect what is inside.")},
    {5, FEMUR, Lang::key("What kind of bones are in your arms and legs?"),
     {Lang::key("Long bones"), Lang::key("Flat bones"), Lang::key("Short bones"), Lang::key("Soft bones")},
     Lang::key("Long bones, like your femur, work as levers when you move.")},
    {5, HAND, Lang::key("Which of these are short bones?"),
     {Lang::key("Wrist bones"), Lang::key("Femur"), Lang::key("Ribs"), Lang::key("Skull")},
     Lang::key("Short bones, like those in your wrist, are about as wide as long.")},
    {5, SPINE, Lang::key("What kind of bones are in your spine?"),
     {Lang::key("Odd-shaped bones"), Lang::key("Long bones"), Lang::key("Flat bones"), Lang::key("Short bones")},
     Lang::key("Vertebrae are odd-shaped bones, with points for muscles to hold.")},
    {5, FEMUR, Lang::key("What makes your bones hard?"), {Lang::key("Calcium"), Lang::key("Sugar"), Lang::key("Water"), Lang::key("Air")},
     Lang::key("Calcium makes bones hard; inside, they are light like a honeycomb.")},
    {5, FOREARM, Lang::key("What happens when a bone breaks?"),
     {Lang::key("It can mend"), Lang::key("It stays broken"), Lang::key("It falls out"), Lang::key("It turns soft")},
     Lang::key("New bone grows across the break; a cast holds it still meanwhile.")},
    {5, FEMUR, Lang::key("What helps your bones grow strong?"),
     {Lang::key("Running, jumping"), Lang::key("Sitting all day"), Lang::key("Sweets"), Lang::key("Fizzy drinks")},
     Lang::key("Bones grow stronger when you run, jump and climb.")},
    {5, KNEE, Lang::key("Where two bones meet, what is there?"), {Lang::key("A joint"), Lang::key("A vein"), Lang::key("A nail"), Lang::key("A tooth")},
     Lang::key("A joint lets two bones move against each other without wearing out.")},

    // ---- 6. Muscles and moving ----
    {6, BICEPS, Lang::key("About how many muscles do you have?"),
     {Lang::key("Over 600"), Lang::key("About 6"), Lang::key("About 60"), Lang::key("Over 6,000")},
     Lang::key("You have over 600 muscles, and they move every part of you.")},
    {6, HEART, Lang::key("Which muscle never stops working?"), {Lang::key("Heart"), Lang::key("Biceps"), Lang::key("Tongue"), Lang::key("Calf muscle")},
     Lang::key("Your heart is a muscle that works all your life with no rest.")},
    {6, BICEPS, Lang::key("True or false: muscles can only pull, not push."), {T, F, "", ""},
     Lang::key("Muscles work in pairs: one pulls to bend, one to straighten.")},
    {6, BICEPS, Lang::key("Which muscle straightens your arm?"), {Lang::key("Triceps"), Lang::key("Biceps"), Lang::key("Calf muscle"), Lang::key("Tongue")},
     Lang::key("Biceps bends your arm and triceps straightens it: a team of two.")},
    {6, ANKLE, Lang::key("What joins a muscle to a bone?"), {Lang::key("Tendon"), Lang::key("Nerve"), Lang::key("Vein"), Lang::key("Nails")},
     Lang::key("Your Achilles tendon joins your calf muscle to your heel.")},
    {6, KNEE, Lang::key("What joins one bone to another at a joint?"),
     {Lang::key("Ligament"), Lang::key("Tendon"), Lang::key("Nerve"), Lang::key("Vein")},
     Lang::key("Ligaments are strong straps that hold your joints together.")},
    {6, KNEE, Lang::key("What is a joint?"),
     {Lang::key("Where bones meet"), Lang::key("A kind of muscle"), Lang::key("A blood tube"), Lang::key("A bone")},
     Lang::key("Joints let you bend. Without them you would be stiff as a board.")},
    {6, KNEE, Lang::key("Which kind of joint is your knee?"),
     {Lang::key("Hinge"), Lang::key("Ball and socket"), Lang::key("Fixed"), Lang::key("Pivot")},
     Lang::key("A hinge joint bends one way, like a door opening and shutting.")},
    {6, SHOULDER, Lang::key("Which joint lets your arm swing round in a circle?"),
     {Lang::key("Shoulder"), Lang::key("Elbow"), Lang::key("Knee"), Lang::key("Knuckle")},
     Lang::key("In a ball and socket joint, a round end turns in a cup.")},
    {6, HIP, Lang::key("Which is your biggest muscle?"),
     {Lang::key("Gluteus maximus"), Lang::key("Biceps"), Lang::key("Triceps"), Lang::key("Tongue")},
     Lang::key("Your gluteus maximus is in your bottom: you sit on it.")},
    {6, BICEPS, Lang::key("What helps your muscles grow strong?"),
     {Lang::key("Exercise"), Lang::key("Sitting still"), Lang::key("Sweets"), Lang::key("Staying up late")},
     Lang::key("Running, climbing and playing make your muscles stronger.")},
    {6, NONE, Lang::key("What do muscles need to move you?"),
     {Lang::key("Energy from food"), Lang::key("Cold water"), Lang::key("Sunglasses"), Lang::key("Noise")},
     Lang::key("Food gives muscles energy, and blood brings it to them.")},
    {6, NONE, Lang::key("Which muscles move when you smile?"),
     {Lang::key("Face muscles"), Lang::key("Leg muscles"), Lang::key("Back muscles"), Lang::key("Arm muscles")},
     Lang::key("Your face has lots of small muscles to make every expression.")},

    // ---- 7. Breathing ----
    {7, LUNGS, Lang::key("What gas do you need from the air you breathe?"),
     {Lang::key("Oxygen"), Lang::key("Carbon dioxide"), Lang::key("Helium"), Lang::key("Smoke")},
     Lang::key("Every part of you needs oxygen, and your blood carries it there.")},
    {7, LUNGS, Lang::key("What waste gas do you breathe out?"),
     {Lang::key("Carbon dioxide"), Lang::key("Helium"), Lang::key("Hydrogen"), Lang::key("Smoke")},
     Lang::key("Plants take in the carbon dioxide that you breathe out.")},
    {7, LUNGS, Lang::key("Where does the air go when you breathe in?"),
     {Lang::key("Your lungs"), Lang::key("Your stomach"), Lang::key("Your bones"), Lang::key("Your ears")},
     Lang::key("Air goes down your windpipe and fills your lungs.")},
    {7, LUNGS, Lang::key("What are the tiny air bags in your lungs called?"),
     {Lang::key("Air sacs"), Lang::key("Air tubes"), Lang::key("Blood cells"), Lang::key("Taste buds")},
     Lang::key("Millions of tiny air sacs pass oxygen into your blood.")},
    {7, DIAPHRAGM, Lang::key("What moves down when you breathe in?"),
     {Lang::key("Your diaphragm"), Lang::key("Your skull"), Lang::key("Your knees"), Lang::key("Your tongue")},
     Lang::key("Your diaphragm flattens and pulls down, so air rushes in.")},
    {7, LUNGS, Lang::key("About how many breaths do you take a minute at rest?"),
     {Lang::key("About 20"), Lang::key("About 2"), Lang::key("About 200"), Lang::key("About 1,000")},
     Lang::key("You breathe faster when you run, to bring in more oxygen.")},
    {7, NOSE, Lang::key("What cleans the air you breathe in?"),
     {Lang::key("Nose hairs"), Lang::key("Teeth"), Lang::key("Toenails"), Lang::key("Eyebrows")},
     Lang::key("Hairs and sticky mucus in your nose catch dust and germs.")},
    {7, LUNGS, Lang::key("What happens to your breathing when you run?"),
     {Lang::key("It gets faster"), Lang::key("It stops"), Lang::key("It gets slower"), Lang::key("Nothing")},
     Lang::key("Busy muscles need more oxygen, so you breathe faster and deeper.")},
    {7, BRAIN, Lang::key("True or false: you can hold your breath for a short while."), {T, F, "", ""},
     Lang::key("You can, but soon your brain makes you breathe again.")},
    {7, BRAIN, Lang::key("True or false: you keep breathing while you are asleep."), {T, F, "", ""},
     Lang::key("Your brain keeps you breathing all night without you thinking.")},
    {7, NONE, Lang::key("Which gas do plants give us?"), {Lang::key("Oxygen"), Lang::key("Smoke"), Lang::key("Helium"), Lang::key("Steam")},
     Lang::key("Plants make oxygen, and we breathe out carbon dioxide for them.")},
    {7, LUNGS, Lang::key("What does smoking do to your lungs?"),
     {Lang::key("Harms them"), Lang::key("Helps them"), Lang::key("Cleans them"), Lang::key("Nothing")},
     Lang::key("Smoke damages the air sacs in your lungs, so they work less well.")},
    {7, TONGUE, Lang::key("How can you breathe when your nose is blocked?"),
     {Lang::key("Through mouth"), Lang::key("Through ears"), Lang::key("Through eyes"), Lang::key("Through skin")},
     Lang::key("Air can come in through your mouth as well as your nose.")},

    // ---- 8. Heart and blood ----
    {8, HEART, Lang::key("Which tubes carry blood away from your heart?"),
     {Lang::key("Arteries"), Lang::key("Veins"), Lang::key("Nerves"), Lang::key("Tendons")},
     Lang::key("Arteries carry blood out; veins bring it back to the heart.")},
    {8, HEART, Lang::key("Which tubes bring blood back to your heart?"),
     {Lang::key("Veins"), Lang::key("Arteries"), Lang::key("Nerves"), Lang::key("Windpipe")},
     Lang::key("Veins look blue through skin, but your blood is always red.")},
    {8, HEART, Lang::key("What do red blood cells carry?"), {Lang::key("Oxygen"), Lang::key("Germs"), Lang::key("Sound"), Lang::key("Bone")},
     Lang::key("Red blood cells pick up oxygen in your lungs and drop it off.")},
    {8, NONE, Lang::key("What do white blood cells do?"),
     {Lang::key("Fight germs"), Lang::key("Carry oxygen"), Lang::key("Make bones"), Lang::key("Help you see")},
     Lang::key("When germs get in, your white blood cells hunt them down.")},
    {8, SKIN, Lang::key("What helps a cut stop bleeding?"), {Lang::key("Platelets"), Lang::key("Tears"), Lang::key("Hair"), Lang::key("Muscles")},
     Lang::key("Platelets stick together in a plug, which becomes a scab.")},
    {8, HEART, Lang::key("Why does your heart beat faster when you run?"),
     {Lang::key("To bring oxygen"), Lang::key("To cool you down"), Lang::key("To make noise"), Lang::key("To mend bones")},
     Lang::key("Busy muscles need more oxygen, so your heart pumps faster.")},
    {8, NONE, Lang::key("Where can you feel your pulse?"),
     {Lang::key("Your wrist"), Lang::key("Your hair"), Lang::key("Your nails"), Lang::key("Your teeth")},
     Lang::key("Your pulse is your heartbeat pushing blood along an artery.")},
    {8, HEART, Lang::key("How many chambers does your heart have?"), {Lang::key("Four"), Lang::key("One"), Lang::key("Two"), Lang::key("Ten")},
     Lang::key("Your heart has four rooms, called chambers, two on each side.")},
    {8, HEART, Lang::key("What stops blood flowing backwards in your heart?"),
     {Lang::key("Valves"), Lang::key("Bones"), Lang::key("Hairs"), Lang::key("Teeth")},
     Lang::key("Valves are like one-way doors between the heart's chambers.")},
    {8, HEART, Lang::key("What does a heartbeat sound like?"), {Lang::key("Lub-dub"), Lang::key("Tick-tock"), Lang::key("Beep"), Lang::key("Splash")},
     Lang::key("Lub-dub is the sound of your heart's valves snapping shut.")},
    {8, NONE, Lang::key("What are the tiniest blood vessels called?"),
     {Lang::key("Capillaries"), Lang::key("Arteries"), Lang::key("Veins"), Lang::key("Tendons")},
     Lang::key("Capillaries are thinner than a hair, and reach every part of you.")},
    {8, NONE, Lang::key("What is the watery part of blood called?"),
     {Lang::key("Plasma"), Lang::key("Marrow"), Lang::key("Saliva"), Lang::key("Bile")},
     Lang::key("Plasma is mostly water. It carries food and waste round you.")},
    {8, FEMUR, Lang::key("Where are new blood cells made?"),
     {Lang::key("Bone marrow"), Lang::key("Stomach"), Lang::key("Lungs"), Lang::key("Skin")},
     Lang::key("Soft marrow inside your bones makes millions of new blood cells.")},
    {8, LUNGS, Lang::key("Where does your blood pick up oxygen?"),
     {Lang::key("In the lungs"), Lang::key("In the stomach"), Lang::key("In the bones"), Lang::key("In the skin")},
     Lang::key("Blood goes from the heart to the lungs, takes oxygen, and goes back.")},
    {8, KIDNEYS, Lang::key("Where is waste cleaned out of your blood?"),
     {Lang::key("In the kidneys"), Lang::key("In the heart"), Lang::key("In the eyes"), Lang::key("In the hair")},
     Lang::key("Your kidneys filter all your blood many times a day.")},
    {8, NONE, Lang::key("What colour is blood?"), {Lang::key("Red"), Lang::key("Blue"), Lang::key("Green"), Lang::key("Yellow")},
     Lang::key("Blood is always red, and brightest when it is full of oxygen.")},

    // ---- 9. Food and teeth ----
    {9, TONGUE, Lang::key("Where does digestion start?"), {Lang::key("Mouth"), Lang::key("Stomach"), Lang::key("Liver"), Lang::key("Bladder")},
     Lang::key("Chewing and saliva start breaking food down in your mouth.")},
    {9, NONE, Lang::key("What do your teeth do to food?"),
     {Lang::key("Cut and grind"), Lang::key("Clean it"), Lang::key("Cook it"), Lang::key("Freeze it")},
     Lang::key("Front teeth bite and cut. Back teeth grind food small.")},
    {9, NONE, Lang::key("How many teeth can a full set have?"),
     {Lang::key("32"), Lang::key("12"), Lang::key("100"), Lang::key("6")},
     Lang::key("Your first 20 teeth fall out, and up to 32 new ones grow in.")},
    {9, STOMACH, Lang::key("What does your stomach add to food?"),
     {Lang::key("Strong juices"), Lang::key("Air"), Lang::key("Sand"), Lang::key("Blood")},
     Lang::key("Stomach juice is so strong that the stomach lines itself with slime.")},
    {9, INTESTINES, Lang::key("Where is most food taken into your blood?"),
     {Lang::key("Small intestine"), Lang::key("Large intestine"), Lang::key("Stomach"), Lang::key("Mouth")},
     Lang::key("Tiny fingers called villi line it and soak up the goodness.")},
    {9, INTESTINES, Lang::key("What does your large intestine take back?"),
     {Lang::key("Water"), Lang::key("Oxygen"), Lang::key("Bones"), Lang::key("Blood")},
     Lang::key("The large intestine soaks water back out of what is left.")},
    {9, LIVER, Lang::key("Which organ makes bile to help digest fat?"),
     {Lang::key("Liver"), Lang::key("Heart"), Lang::key("Lungs"), Lang::key("Kidneys")},
     Lang::key("Bile from your liver breaks fat into tiny drops.")},
    {9, WINDPIPE, Lang::key("What stops food going down your windpipe?"),
     {Lang::key("Epiglottis"), Lang::key("Your teeth"), Lang::key("Your nose"), Lang::key("Your ribs")},
     Lang::key("A little flap, the epiglottis, shuts when you swallow.")},
    {9, INTESTINES, Lang::key("Why is fibre good for you?"),
     {Lang::key("Helps food move"), Lang::key("Makes you taller"), Lang::key("Turns hair red"), Lang::key("Stops sneezes")},
     Lang::key("Fibre in fruit, vegetables and beans keeps your gut working well.")},
    {9, INTESTINES, Lang::key("How long does food take to go all the way through you?"),
     {Lang::key("A day or two"), Lang::key("A minute"), Lang::key("A month"), Lang::key("A year")},
     Lang::key("Food takes about one to three days to go all the way through.")},
    {9, NONE, Lang::key("Which teeth bite and cut?"), {Lang::key("Front teeth"), Lang::key("Back teeth"), Lang::key("Gums"), Lang::key("Tongue")},
     Lang::key("Your front teeth, the incisors, have sharp edges for biting.")},
    {9, NONE, Lang::key("What are your big flat back teeth called?"),
     {Lang::key("Molars"), Lang::key("Incisors"), Lang::key("Fangs"), Lang::key("Gums")},
     Lang::key("Molars have wide tops that grind food into small pieces.")},
    {9, NONE, Lang::key("What is the hard outside of a tooth?"), {Lang::key("Enamel"), Lang::key("Marrow"), Lang::key("Skin"), Lang::key("Plastic")},
     Lang::key("Enamel is the hardest thing in your body, harder than bone.")},
    {9, NONE, Lang::key("What makes holes in teeth?"),
     {Lang::key("Sugar and germs"), Lang::key("Water"), Lang::key("Milk"), Lang::key("Brushing")},
     Lang::key("Germs feed on sugar and make acid that wears holes in teeth.")},
    {9, TONGUE, Lang::key("What is saliva for?"), {Lang::key("Wetting food"), Lang::key("Seeing"), Lang::key("Hearing sounds"), Lang::key("Breathing")},
     Lang::key("Saliva makes food soft and slippery, and starts to digest it.")},
    {9, FOOD_PIPE, Lang::key("What pushes food down your food pipe?"),
     {Lang::key("Muscles"), Lang::key("Your tongue"), Lang::key("Air"), Lang::key("Your teeth")},
     Lang::key("Muscles squeeze food down in waves, even if you are upside down.")},

    // ---- 10. Brain and nerves ----
    {10, BRAIN, Lang::key("What does your brain do while you sleep?"),
     {Lang::key("Keeps working"), Lang::key("Switches off"), Lang::key("Falls out"), Lang::key("Shrinks")},
     Lang::key("Your brain keeps your heart and breathing going, and sorts memories.")},
    {10, BRAIN, Lang::key("What carries messages between brain and body?"),
     {Lang::key("Nerves"), Lang::key("Veins"), Lang::key("Bones"), Lang::key("Hair")},
     Lang::key("Nerve messages travel faster than a racing car.")},
    {10, SPINAL_CORD, Lang::key("What runs down your back inside your spine?"),
     {Lang::key("Spinal cord"), Lang::key("Windpipe"), Lang::key("Food pipe"), Lang::key("Femur")},
     Lang::key("Your spinal cord is the main road for messages to and from the brain.")},
    {10, SPINAL_CORD, Lang::key("What is a fast move you do without thinking?"),
     {Lang::key("A reflex"), Lang::key("A memory"), Lang::key("A dream"), Lang::key("A habit")},
     Lang::key("A reflex, like pulling away from heat, happens before you think.")},
    {10, BRAIN, Lang::key("Which part of your brain helps you balance?"),
     {Lang::key("Cerebellum"), Lang::key("Skull"), Lang::key("Spinal cord"), Lang::key("Eardrum")},
     Lang::key("The cerebellum, at the back of your brain, keeps your moves smooth.")},
    {10, BRAIN, Lang::key("Which side of your brain moves your right hand?"),
     {Lang::key("The left side"), Lang::key("The right side"), Lang::key("The front"), Lang::key("The back")},
     Lang::key("Each side of your brain looks after the other side of your body.")},
    {10, BRAIN, Lang::key("What helps you remember what you learn?"),
     {Lang::key("Practice"), Lang::key("Sweets"), Lang::key("Shouting"), Lang::key("Squinting")},
     Lang::key("Practice and good sleep help your brain keep what you learn.")},
    {10, BRAIN, Lang::key("True or false: your brain itself can feel pain."), {F, T, "", ""},
     Lang::key("The brain has no pain sensors; a headache comes from round it.")},
    {10, BRAIN, Lang::key("What does your brain use for fuel?"),
     {Lang::key("Sugar from food"), Lang::key("Air only"), Lang::key("Water only"), Lang::key("Light")},
     Lang::key("Your brain runs on sugar from food and oxygen from your blood.")},

    // ---- 11. Skin, hair, growing ----
    {11, SKIN, Lang::key("What is the top layer of your skin called?"),
     {Lang::key("Epidermis"), Lang::key("Marrow"), Lang::key("Enamel"), Lang::key("Plasma")},
     Lang::key("The epidermis is your outer skin, and it is always renewing.")},
    {11, SKIN, Lang::key("What gives your skin its colour?"), {Lang::key("Melanin"), Lang::key("Bile"), Lang::key("Plasma"), Lang::key("Saliva")},
     Lang::key("Melanin gives skin, hair and eyes their colour.")},
    {11, SKIN, Lang::key("Why do you sweat?"), {Lang::key("To cool down"), Lang::key("To warm up"), Lang::key("To grow"), Lang::key("To see")},
     Lang::key("Sweat dries on your skin, and that cools you down.")},
    {11, NONE, Lang::key("What are your nails made of?"), {Lang::key("Keratin"), Lang::key("Bone"), Lang::key("Enamel"), Lang::key("Muscle")},
     Lang::key("Keratin is tough stuff, and your hair is made of it too.")},
    {11, SKIN, Lang::key("What makes goose bumps?"),
     {Lang::key("Tiny muscles"), Lang::key("Cold blood"), Lang::key("Your bones"), Lang::key("Sweat")},
     Lang::key("Tiny muscles pull each hair up when you are cold or scared.")},
    {11, SKIN, Lang::key("What does a scab do?"),
     {Lang::key("Covers a cut"), Lang::key("Makes you itch"), Lang::key("Grows hair"), Lang::key("Holds sweat")},
     Lang::key("A scab keeps germs out while new skin grows underneath.")},
    {11, SKIN, Lang::key("Where does each hair grow from?"),
     {Lang::key("A follicle"), Lang::key("A bone"), Lang::key("A vein"), Lang::key("A nail")},
     Lang::key("Each hair grows from a tiny pit in your skin called a follicle.")},
    {11, SKIN, Lang::key("True or false: you have hair almost all over you."), {T, F, "", ""},
     Lang::key("Most of it is fine and pale; palms and soles have none.")},
    {11, FEMUR, Lang::key("How does your body grow taller?"),
     {Lang::key("Bones get longer"), Lang::key("Skin stretches"), Lang::key("Hair grows"), Lang::key("Muscles shrink")},
     Lang::key("Growth plates near the ends of long bones add new bone.")},
    {11, BRAIN, Lang::key("When do you grow the most?"),
     {Lang::key("While asleep"), Lang::key("While eating"), Lang::key("While reading"), Lang::key("Never")},
     Lang::key("Your body makes most of its growth hormone while you sleep.")},
    {11, NONE, Lang::key("How many first teeth do you get?"), {Lang::key("20"), Lang::key("32"), Lang::key("10"), Lang::key("50")},
     Lang::key("Your 20 first teeth fall out to make room for bigger ones.")},
    {11, NONE, Lang::key("What pushes a first tooth out?"),
     {Lang::key("A new tooth"), Lang::key("Your tongue"), Lang::key("Food"), Lang::key("Brushing")},
     Lang::key("The new tooth grows underneath and pushes the old one out.")},
    {11, NONE, Lang::key("True or false: everybody grows at the same speed."), {F, T, "", ""},
     Lang::key("Everybody grows at their own speed, and that is fine.")},
    {11, NONE, Lang::key("What do your fingerprints help you do?"),
     {Lang::key("Grip and feel"), Lang::key("Hear"), Lang::key("Breathe"), Lang::key("See")},
     Lang::key("Fingerprints help you grip and feel, and nobody shares yours.")},
    {11, SKIN, Lang::key("About how often is your top layer of skin replaced?"),
     {Lang::key("Once a month"), Lang::key("Every day"), Lang::key("Once a year"), Lang::key("Never")},
     Lang::key("Your top layer of skin is replaced about once a month.")},
    {11, EYES, Lang::key("What do your eyebrows do?"),
     {Lang::key("Keep sweat out"), Lang::key("Help you hear"), Lang::key("Help you smell"), Lang::key("Hold your hat")},
     Lang::key("Eyebrows steer sweat and rain away from your eyes.")},
    {11, SKIN, Lang::key("What under your skin keeps you warm?"),
     {Lang::key("A layer of fat"), Lang::key("Your bones"), Lang::key("Your nails"), Lang::key("Your teeth")},
     Lang::key("A layer of fat under your skin keeps you warm, like a blanket.")},
    {11, SKIN, Lang::key("What does sunshine help your skin make?"),
     {Lang::key("Vitamin D"), Lang::key("Sugar"), Lang::key("Bile"), Lang::key("Sweat")},
     Lang::key("Sunshine helps your skin make vitamin D, which builds bones.")},
    {11, SKIN, Lang::key("True or false: your skin can mend itself."), {T, F, "", ""},
     Lang::key("Small cuts heal on their own as new skin grows over them.")},
    {11, SKIN, Lang::key("Where is your skin thickest?"),
     {Lang::key("Soles of feet"), Lang::key("Eyelids"), Lang::key("Lips"), Lang::key("Ears")},
     Lang::key("Skin on your soles is thick; on your eyelids it is the thinnest.")},

    // ---- 12. Staying healthy ----
    {12, NONE, Lang::key("When should you wash your hands?"),
     {Lang::key("Before eating"), Lang::key("Once a year"), Lang::key("Never"), Lang::key("Only at night")},
     Lang::key("Washing with soap for 20 seconds gets germs off your hands.")},
    {12, BRAIN, Lang::key("Why do you need sleep?"),
     {Lang::key("To rest and grow"), Lang::key("To get thirsty"), Lang::key("To make noise"), Lang::key("To stay cold")},
     Lang::key("While you sleep, your body grows and your brain sorts your day.")},
    {12, NONE, Lang::key("What is the best drink when you are thirsty?"),
     {Lang::key("Water"), Lang::key("Fizzy drink"), Lang::key("Syrup"), Lang::key("Milkshake")},
     Lang::key("Your body is more than half water, so drink when you are thirsty.")},
    {12, NONE, Lang::key("How long should you brush your teeth?"),
     {Lang::key("Two minutes"), Lang::key("Two seconds"), Lang::key("Two hours"), Lang::key("Ten seconds")},
     Lang::key("Brush twice a day, for two minutes, to keep your teeth healthy.")},
    {12, NONE, Lang::key("Which food gives you the most vitamins?"),
     {Lang::key("Fruit and veg"), Lang::key("Sweets"), Lang::key("Fizzy drinks"), Lang::key("Candy floss")},
     Lang::key("Fruit and vegetables of many colours give you many vitamins.")},
    {12, SKIN, Lang::key("What helps stop the sun burning your skin?"),
     {Lang::key("Sun cream"), Lang::key("Glitter"), Lang::key("Cold water"), Lang::key("Perfume")},
     Lang::key("Sun cream, a hat and shade stop the sun burning your skin.")},
    {12, SPINE, Lang::key("True or false: you are a little taller in the morning."), {T, F, "", ""},
     Lang::key("In the day your spine squashes a little; at night it stretches.")},
    {12, HEART, Lang::key("True or false: your heart stops when you sneeze."), {F, T, "", ""},
     Lang::key("A sneeze can change your heartbeat for a moment, but never stops it.")},
    {12, SKIN, Lang::key("True or false: you lose bits of skin all the time."), {T, F, "", ""},
     Lang::key("You lose thousands of tiny skin flakes a minute, and new skin grows.")},
    {12, BRAIN, Lang::key("True or false: you use only a tenth of your brain."), {F, T, "", ""},
     Lang::key("That is a myth. You use all of your brain, just not all at once.")},
    {12, NONE, Lang::key("True or false: the hair you can see is alive."), {F, T, "", ""},
     Lang::key("Hair and nails you can see are not alive, so cutting them is fine.")},
    {12, HEART, Lang::key("True or false: blood is blue inside your veins."), {F, T, "", ""},
     Lang::key("Blood is always red. Veins only look blue through your skin.")},
    {12, NOSE, Lang::key("What should you do when you sneeze?"),
     {Lang::key("Use a tissue"), Lang::key("Sneeze on food"), Lang::key("Hold your nose"), Lang::key("Shout")},
     Lang::key("Catch a sneeze in a tissue or your elbow to keep germs in.")},
    {12, HEART, Lang::key("Which of these is good exercise?"),
     {Lang::key("Riding a bike"), Lang::key("Watching TV"), Lang::key("Sleeping all day"), Lang::key("Eating cake")},
     Lang::key("An hour of active play a day keeps your heart and muscles strong.")},
    {12, SKIN, Lang::key("What does your body do when you are cold?"),
     {Lang::key("Shivers"), Lang::key("Sweats"), Lang::key("Yawns"), Lang::key("Burps")},
     Lang::key("Shivering muscles make heat to warm you up.")},
    {12, BRAIN, Lang::key("How much sleep does a growing body need?"),
     {Lang::key("About 10 hours"), Lang::key("About 2 hours"), Lang::key("About 20 hours"), Lang::key("None at all")},
     Lang::key("Growing bodies need lots of sleep: about 9 to 12 hours a night.")},
    {12, NONE, Lang::key("Which is the healthiest snack?"),
     {Lang::key("An apple"), Lang::key("Sweets"), Lang::key("Crisps"), Lang::key("A fizzy drink")},
     Lang::key("Fruit gives you vitamins and fibre along with its sugar.")},
    {12, NONE, Lang::key("What does washing your hands get rid of?"),
     {Lang::key("Germs"), Lang::key("Bones"), Lang::key("Muscles"), Lang::key("Freckles")},
     Lang::key("Soap breaks up germs so the water can wash them away.")},
    {12, SKULL, Lang::key("Why wear a helmet on a bike?"),
     {Lang::key("Guard your head"), Lang::key("Keep hair dry"), Lang::key("Look taller"), Lang::key("Hear better")},
     Lang::key("A helmet guards your skull and the brain inside it.")},
    {12, HEART, Lang::key("What does exercise do for your heart?"),
     {Lang::key("Makes it strong"), Lang::key("Makes it smaller"), Lang::key("Stops it"), Lang::key("Nothing")},
     Lang::key("Your heart is a muscle, so exercise makes it stronger.")},
    {12, BICEPS, Lang::key("Which food helps build muscles?"),
     {Lang::key("Beans and eggs"), Lang::key("Sweets"), Lang::key("Fizzy drinks"), Lang::key("Candy floss")},
     Lang::key("Protein in beans, eggs, fish and meat builds and mends muscles.")},
    {12, NONE, Lang::key("What should you do if you feel ill?"),
     {Lang::key("Tell someone"), Lang::key("Hide it"), Lang::key("Run fast"), Lang::key("Eat sweets")},
     Lang::key("Always tell someone who looks after you when you feel unwell.")},
    {12, HEART, Lang::key("True or false: your heart beats over 100,000 times a day."), {T, F, "", ""},
     Lang::key("Your heart beats about once a second or faster, day and night.")},
    {12, EYES, Lang::key("True or false: you blink thousands of times a day."), {T, F, "", ""},
     Lang::key("You blink about 15 times a minute, to keep your eyes clean and wet.")},
    {12, STOMACH, Lang::key("True or false: your stomach makes a new lining every few days."), {T, F, "", ""},
     Lang::key("A fresh lining every few days stops your stomach digesting itself.")},
    {12, NONE, Lang::key("Which drink is kindest to your teeth?"),
     {Lang::key("Water"), Lang::key("Fizzy drink"), Lang::key("Syrup"), Lang::key("Cola")},
     Lang::key("Water has no sugar, so it cannot feed the germs on your teeth.")},
};

constexpr uint16_t ROW_COUNT = sizeof(ROWS) / sizeof(ROWS[0]);

/* A journey asked in order: what comes after a step, and what comes just
 * before one. Every step is a different word, and the wrong answers are the
 * journey's other steps. */
constexpr uint8_t STEPS_MAX = 5;
struct Journey {
    uint8_t level;
    const char* intro;   // "Breathing in"
    uint8_t count;
    const char* steps[STEPS_MAX];
    const char* lower[STEPS_MAX];
    uint8_t parts[STEPS_MAX];
    const char* fact;
};

constexpr Journey JOURNEYS[] = {
    {6, Lang::key("Moving your arm"), 5, {Lang::key("Brain"), Lang::key("Nerve"), Lang::key("Muscle"), Lang::key("Tendon"), Lang::key("Bone")},
     {Lang::key("brain"), Lang::key("nerve"), Lang::key("muscle"), Lang::key("tendon"), Lang::key("bone")}, {BRAIN, NONE, BICEPS, NONE, HUMERUS},
     Lang::key("Brain to nerve to muscle; the muscle pulls a tendon, the tendon a bone.")},
    {7, Lang::key("Breathing in"), 5, {Lang::key("Nose"), Lang::key("Windpipe"), Lang::key("Air tubes"), Lang::key("Air sacs"), Lang::key("Blood")},
     {Lang::key("nose"), Lang::key("windpipe"), Lang::key("air tubes"), Lang::key("air sacs"), Lang::key("blood")}, {NOSE, WINDPIPE, LUNGS, LUNGS, HEART},
     Lang::key("Nose, windpipe, air tubes, air sacs; then oxygen goes into your blood.")},
    {8, Lang::key("As blood goes round"), 4, {Lang::key("Heart"), Lang::key("Arteries"), Lang::key("Body"), Lang::key("Veins"), ""},
     {Lang::key("heart"), Lang::key("arteries"), Lang::key("body"), Lang::key("veins"), ""}, {HEART, HEART, NONE, HEART, NONE},
     Lang::key("Your heart pumps blood out in arteries; veins bring it back again.")},
    {9, Lang::key("On food's journey"), 5, {Lang::key("Mouth"), Lang::key("Food pipe"), Lang::key("Stomach"), Lang::key("Small intestine"), Lang::key("Large intestine")},
     {Lang::key("mouth"), Lang::key("food pipe"), Lang::key("stomach"), Lang::key("small intestine"), Lang::key("large intestine")},
     {TONGUE, FOOD_PIPE, STOMACH, INTESTINES, INTESTINES},
     Lang::key("Mouth, food pipe, stomach, small intestine, large intestine.")},
    {10, Lang::key("Light into your eye"), 5, {Lang::key("Pupil"), Lang::key("Lens"), Lang::key("Retina"), Lang::key("Optic nerve"), Lang::key("Brain")},
     {Lang::key("pupil"), Lang::key("lens"), Lang::key("retina"), Lang::key("optic nerve"), Lang::key("brain")}, {EYES, EYES, EYES, BRAIN, BRAIN},
     Lang::key("Pupil, lens, retina; then the optic nerve tells your brain.")},
    {10, Lang::key("Sound into your ear"), 5, {Lang::key("Ear flap"), Lang::key("Ear canal"), Lang::key("Eardrum"), Lang::key("Ear bones"), Lang::key("Cochlea")},
     {Lang::key("ear flap"), Lang::key("ear canal"), Lang::key("eardrum"), Lang::key("ear bones"), Lang::key("cochlea")}, {EARS, EARS, EARS, EARS, EARS},
     Lang::key("Flap, canal, eardrum, tiny bones, cochlea; then a nerve to the brain.")},
    {10, Lang::key("A touch message"), 4, {Lang::key("Skin"), Lang::key("Nerve"), Lang::key("Spinal cord"), Lang::key("Brain"), ""},
     {Lang::key("skin"), Lang::key("nerve"), Lang::key("spinal cord"), Lang::key("brain"), ""}, {SKIN, NONE, SPINAL_CORD, BRAIN, NONE},
     Lang::key("A touch sensor in your skin sends its message up to your brain.")},
};
constexpr uint8_t JOURNEY_COUNT = sizeof(JOURNEYS) / sizeof(JOURNEYS[0]);

/* What each level generates besides its written rows. */
constexpr uint8_t NO_KIND = 0xFF;
struct Plan {
    uint8_t whereKind;   // a where-is-it question per part of this kind
    uint8_t jobKind;     // two job questions per part of this kind with a job
};
constexpr Plan PLANS[LEVEL_COUNT] = {
    {SENSE, SENSE},     {NO_KIND, ORGAN},   {ORGAN, NO_KIND},   {BONE, NO_KIND},
    {NO_KIND, BONE},    {MOVER, MOVER},     {NO_KIND, NO_KIND}, {NO_KIND, NO_KIND},
    {NO_KIND, NO_KIND}, {NO_KIND, NO_KIND}, {NO_KIND, NO_KIND}, {NO_KIND, NO_KIND},
};

inline uint8_t kindCount(uint8_t kind) {
    uint8_t n = 0;
    for (uint8_t p = 1; p < PART_COUNT; ++p) n = static_cast<uint8_t>(n + (PARTS[p].kind == kind));
    return n;
}
inline uint8_t jobCount(uint8_t kind) {
    uint8_t n = 0;
    for (uint8_t p = 1; p < PART_COUNT; ++p)
        n = static_cast<uint8_t>(n + (PARTS[p].kind == kind && PARTS[p].job != nullptr));
    return n;
}
/* The n-th part (from 0) of a kind, among those with a job if `withJob`. */
inline uint8_t kindPart(uint8_t kind, uint8_t n, bool withJob = false) {
    for (uint8_t p = 1; p < PART_COUNT; ++p) {
        if (PARTS[p].kind != kind || (withJob && PARTS[p].job == nullptr)) continue;
        if (n-- == 0) return p;
    }
    return NONE;
}

inline uint8_t journeyQuestions(const Journey& j) { return static_cast<uint8_t>(2 * (j.count - 1)); }

inline uint8_t generatedCount(uint8_t level) {
    level = clampLevel(level);
    const Plan& plan = PLANS[level - 1];
    uint8_t n = 0;
    if (plan.whereKind != NO_KIND) n = static_cast<uint8_t>(n + kindCount(plan.whereKind));
    if (plan.jobKind != NO_KIND) n = static_cast<uint8_t>(n + 2 * jobCount(plan.jobKind));
    for (uint8_t j = 0; j < JOURNEY_COUNT; ++j)
        if (JOURNEYS[j].level == level) n = static_cast<uint8_t>(n + journeyQuestions(JOURNEYS[j]));
    return n;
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

constexpr uint8_t TEXT_MAX = 80;
constexpr uint8_t OPTION_MAX = 20;
constexpr uint8_t FACT_MAX = 80;
/* The question is composed in the language that is current when it is made
 * (a template and a name, each translated), so its buffer has room for a
 * translation: three times the English budget. The options and the fact are
 * kept in English and translated as they are drawn. */
constexpr size_t TEXT_ROOM = 3 * TEXT_MAX;

/* A question as the screen shows it. options[0] is the answer; `count` is 4,
 * or 2 for true or false. `part` is lit on the body -- from the start when
 * `showFirst` (the question is which part it is), else once answered. */
struct Question {
    char text[TEXT_ROOM];   // in the language make() was given
    char options[4][OPTION_MAX];
    char fact[FACT_MAX];
    uint8_t count;
    uint8_t part;
    bool showFirst;
    bool skeleton;   // the body is drawn with its skeleton
};

/* A joint is where bones meet, so it is shown on the skeleton too. */
inline bool onSkeleton(uint8_t part) {
    return part < PART_COUNT && (PARTS[part].kind == BONE || part == SHOULDER || part == ELBOW ||
                                 part == HIP || part == KNEE || part == ANKLE);
}

/* The skeleton is drawn for every question of the two bones levels, and
 * for any bone or joint. */
inline bool skeletonLevel(uint8_t level) { return level == 4 || level == 5; }

namespace detail {
inline uint32_t stir(uint32_t& s) {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
}
inline int dist(int a, int b) { return a > b ? a - b : b - a; }

/* The three parts of `kind` nearest `ans` in the body (with a job, if
 * `withJob`), ties to the earlier part. */
inline void nearest(uint8_t kind, uint8_t ans, bool withJob, uint8_t out[3]) {
    uint8_t used[4] = {ans, NONE, NONE, NONE};
    for (uint8_t slot = 1; slot < 4; ++slot) {
        uint8_t best = NONE;
        int bestD = 1000;
        for (uint8_t p = 1; p < PART_COUNT; ++p) {
            if (PARTS[p].kind != kind || (withJob && PARTS[p].job == nullptr)) continue;
            bool taken = false;
            for (uint8_t k = 0; k < slot; ++k) taken = taken || used[k] == p;
            if (taken) continue;
            const int d = dist(PARTS[p].y, PARTS[ans].y);
            if (d < bestD) {
                bestD = d;
                best = p;
            }
        }
        used[slot] = best;
        out[slot - 1] = best;
    }
}

/* `text` with its first letter made small or big, into `out`. */
inline void withFirst(char* out, size_t len, const char* text, bool big) {
    snprintf(out, len, "%s", text);
    if (out[0] >= 'a' && out[0] <= 'z' && big) out[0] = static_cast<char>(out[0] - 'a' + 'A');
    if (out[0] >= 'A' && out[0] <= 'Z' && !big) out[0] = static_cast<char>(out[0] - 'A' + 'a');
}
}  // namespace detail

inline void makeQuestion(uint8_t level, uint16_t item, uint32_t seed, Question& q, Lang::Words tr);

/* Question `item` of `level` (item < poolSize(level)). The question is
 * written through `tr`: the game passes Lang::tr, and makes the question
 * again (same level, item and seed) when it comes back, so a change of
 * language while it was kept does not leave the old language's bytes. The
 * options and the fact stay English. */
inline void make(uint8_t level, uint16_t item, uint32_t seed, Question& q, Lang::Words tr = Lang::asIs) {
    makeQuestion(level, item, seed, q, tr);
    q.skeleton = skeletonLevel(clampLevel(level)) || onSkeleton(q.part);
}

inline void makeQuestion(uint8_t level, uint16_t item, uint32_t seed, Question& q, Lang::Words tr) {
    level = clampLevel(level);
    uint32_t s = seed == 0 ? 0x2545F491u : seed;
    q.count = 4;
    q.part = NONE;
    q.showFirst = false;
    q.skeleton = false;
    const uint8_t rows = rowCount(level);
    if (item < rows) {
        uint16_t k = item;
        for (uint16_t i = 0; i < ROW_COUNT; ++i) {
            if (ROWS[i].level != level) continue;
            if (k-- == 0) {
                snprintf(q.text, TEXT_ROOM, "%s", tr(ROWS[i].question));
                for (uint8_t o = 0; o < 4; ++o) snprintf(q.options[o], OPTION_MAX, "%s", ROWS[i].options[o]);
                snprintf(q.fact, FACT_MAX, "%s", ROWS[i].fact);
                q.count = ROWS[i].options[2][0] == '\0' ? 2 : 4;
                q.part = ROWS[i].part;
                return;
            }
        }
    }
    const uint8_t gen = generatedCount(level);
    if (gen == 0) {
        makeQuestion(level, 0, seed, q, tr);
        return;
    }
    uint8_t g = static_cast<uint8_t>((item - rows) % gen);
    const Plan& plan = PLANS[level - 1];

    /* Where is it: the part lit, its three nearest neighbours of its kind. */
    if (plan.whereKind != NO_KIND) {
        const uint8_t n = kindCount(plan.whereKind);
        if (g < n) {
            static constexpr const char* ASK[4] = {
                Lang::key("Which sense organ is lit up on the body?"), Lang::key("Which organ is lit up on the body?"),
                Lang::key("Which bone is lit up on the body?"), Lang::key("Which muscle or joint is lit up?")};
            const uint8_t ans = kindPart(plan.whereKind, g);
            uint8_t wrong[3];
            detail::nearest(plan.whereKind, ans, false, wrong);
            snprintf(q.text, TEXT_ROOM, "%s", tr(ASK[plan.whereKind]));
            snprintf(q.options[0], OPTION_MAX, "%s", PARTS[ans].name);
            for (uint8_t o = 0; o < 3; ++o) snprintf(q.options[o + 1], OPTION_MAX, "%s", PARTS[wrong[o]].name);
            snprintf(q.fact, FACT_MAX, "%s", PARTS[ans].fact);
            q.part = ans;
            q.showFirst = true;
            return;
        }
        g = static_cast<uint8_t>(g - n);
    }

    /* What is its job, and which part does this job. */
    if (plan.jobKind != NO_KIND) {
        const uint8_t n = jobCount(plan.jobKind);
        if (g < 2 * n) {
            const bool askJob = g < n;
            const uint8_t ans = kindPart(plan.jobKind, static_cast<uint8_t>(askJob ? g : g - n), true);
            uint8_t wrong[3];
            detail::nearest(plan.jobKind, ans, true, wrong);
            /* The name or job goes into the sentence translated, then with a
             * small first letter -- which withFirst() makes only of a plain
             * Latin capital, so a Cyrillic one stays as it is. */
            char a[3 * OPTION_MAX];
            if (askJob) {
                detail::withFirst(a, sizeof(a), tr(PARTS[ans].name), false);
                snprintf(q.text, TEXT_ROOM, tr("What is the job of your %s?"), a);
                snprintf(q.options[0], OPTION_MAX, "%s", PARTS[ans].job);
                for (uint8_t o = 0; o < 3; ++o) snprintf(q.options[o + 1], OPTION_MAX, "%s", PARTS[wrong[o]].job);
            } else {
                detail::withFirst(a, sizeof(a), tr(PARTS[ans].job), false);
                snprintf(q.text, TEXT_ROOM, tr("Which part's job is to %s?"), a);
                snprintf(q.options[0], OPTION_MAX, "%s", PARTS[ans].name);
                for (uint8_t o = 0; o < 3; ++o) snprintf(q.options[o + 1], OPTION_MAX, "%s", PARTS[wrong[o]].name);
            }
            snprintf(q.fact, FACT_MAX, "%s", PARTS[ans].fact);
            q.part = ans;
            return;
        }
        g = static_cast<uint8_t>(g - 2 * n);
    }

    /* Steps in order. */
    for (uint8_t ji = 0; ji < JOURNEY_COUNT; ++ji) {
        const Journey& j = JOURNEYS[ji];
        if (j.level != level) continue;
        if (g >= journeyQuestions(j)) {
            g = static_cast<uint8_t>(g - journeyQuestions(j));
            continue;
        }
        const uint8_t half = static_cast<uint8_t>(j.count - 1);
        uint8_t ans;
        if (g < half) {
            ans = static_cast<uint8_t>(g + 1);
            snprintf(q.text, TEXT_ROOM, tr("%s, what comes after the %s?"), tr(j.intro), tr(j.lower[g]));
        } else {
            const uint8_t x = static_cast<uint8_t>(g - half + 1);
            ans = static_cast<uint8_t>(x - 1);
            snprintf(q.text, TEXT_ROOM, tr("%s, what comes just before the %s?"), tr(j.intro), tr(j.lower[x]));
        }
        snprintf(q.options[0], OPTION_MAX, "%s", j.steps[ans]);
        q.part = j.parts[ans];
        /* The other steps are the wrong answers: with four steps all three,
         * with five the three a random one leaves out. */
        uint8_t skip = ans;
        if (j.count > 4) {
            do {
                skip = static_cast<uint8_t>(detail::stir(s) % j.count);
            } while (skip == ans);
        }
        uint8_t slot = 1;
        for (uint8_t c = 0; c < j.count && slot < 4; ++c) {
            if (c == ans || c == skip) continue;
            snprintf(q.options[slot++], OPTION_MAX, "%s", j.steps[c]);
        }
        snprintf(q.fact, FACT_MAX, "%s", j.fact);
        return;
    }
    makeQuestion(level, 0, seed, q, tr);
}

}  // namespace HumanBodyCourse
