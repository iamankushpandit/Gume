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
    "Your senses",    "What organs do",   "Where organs are",   "Bones by name",
    "What bones do",  "Muscles, moving",  "Breathing",          "Heart and blood",
    "Food and teeth", "Brain and nerves", "Skin, hair, growing", "Staying healthy",
};

inline uint8_t clampLevel(uint8_t level) {
    return level == 0 ? 1 : (level > LEVEL_COUNT ? LEVEL_COUNT : level);
}
inline const char* levelName(uint8_t level) { return LEVEL_NAMES[clampLevel(level) - 1]; }

constexpr uint8_t LEVEL_LINE_MAX = 30;
inline int levelLine(uint8_t level, char* out, size_t len) {
    return snprintf(out, len, "Level %u: %s", static_cast<unsigned>(clampLevel(level)),
                    levelName(level));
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

constexpr PartInfo PARTS[PART_COUNT] = {
    {"", SENSE, 0, nullptr, ""},
    {"Brain", ORGAN, 15, "Run your body", "Your brain thinks, feels and tells every part of you what to do."},
    {"Eyes", SENSE, 20, "See", "Your eyes take in light, and your brain turns it into pictures."},
    {"Ears", SENSE, 21, "Hear", "Your ears catch sounds. Deep inside, they help you balance too."},
    {"Nose", SENSE, 23, "Smell", "Your nose smells, and it warms and cleans the air you breathe."},
    {"Tongue", SENSE, 28, "Taste", "Your tongue tastes sweet, salty, sour and bitter things."},
    {"Skin", SENSE, 100, "Feel touch", "Skin is your biggest organ. It feels touch and keeps germs out."},
    {"Heart", ORGAN, 59, "Pump blood", "Your heart is a muscle that pumps blood all round your body."},
    {"Lungs", ORGAN, 60, "Breathe air", "Your lungs take in air and pass its oxygen into your blood."},
    {"Windpipe", ORGAN, 40, "Carry air", "Your windpipe carries air from your nose and mouth to your lungs."},
    {"Food pipe", ORGAN, 50, "Carry food down", "Your food pipe squeezes each mouthful down to your stomach."},
    {"Stomach", ORGAN, 80, "Mash food", "Your stomach churns food with strong juices into a thick soup."},
    {"Liver", ORGAN, 77, "Make bile", "Your liver makes bile for digesting fat, and cleans your blood."},
    {"Kidneys", ORGAN, 91, "Make urine", "Your two kidneys clean your blood and make urine from the waste."},
    {"Intestines", ORGAN, 98, "Soak up food", "Your intestines take the goodness out of food as it passes."},
    {"Bladder", ORGAN, 113, "Hold urine", "Your bladder holds urine until you go to the toilet."},
    {"Spinal cord", ORGAN, 70, "Carry messages", "Your spinal cord carries messages between brain and body."},
    {"Skull", BONE, 18, "Guard your brain", "Your skull is a helmet of bone that keeps your brain safe."},
    {"Jawbone", BONE, 28, "Chew and talk", "Your jawbone, the mandible, moves to let you chew and talk."},
    {"Collarbone", BONE, 41, "Brace shoulders", "Your collarbone, the clavicle, holds your shoulder out wide."},
    {"Shoulder blade", BONE, 50, nullptr, "Your shoulder blade, the scapula, is a flat bone on your back."},
    {"Breastbone", BONE, 58, "Join the ribs", "Your breastbone, the sternum, holds the front ends of your ribs."},
    {"Ribs", BONE, 61, "Guard your lungs", "Your ribs make a cage that guards your heart and lungs."},
    {"Spine", BONE, 75, "Hold you upright", "Your spine is a stack of small bones that holds you upright."},
    {"Upper arm bone", BONE, 62, nullptr, "Your upper arm bone is called the humerus."},
    {"Forearm bones", BONE, 100, nullptr, "Your forearm has two bones side by side: the radius and ulna."},
    {"Pelvis", BONE, 109, "Join legs on", "Your pelvis is a ring of bone. Your legs join on to it."},
    {"Hand bones", BONE, 128, "Let fingers grip", "Your hands have lots of small bones, so fingers can bend and grip."},
    {"Femur", BONE, 133, "Bear your weight", "Your femur, in your thigh, is the longest bone in your body."},
    {"Kneecap", BONE, 152, "Shield your knee", "Your kneecap, the patella, is a small bone that guards your knee."},
    {"Shin bone", BONE, 170, nullptr, "Your shin bone, the tibia, carries your weight down to your foot."},
    {"Calf bone", BONE, 172, nullptr, "Your calf bone, the fibula, is the thin bone beside your shin bone."},
    {"Foot bones", BONE, 190, "Help you walk", "Each foot has 26 bones that work together like a springy arch."},
    {"Biceps", MOVER, 61, "Bend your arm", "Your biceps muscle pulls on a bone to bend your arm."},
    {"Diaphragm", MOVER, 75, "Help you breathe", "Your diaphragm pulls down under your lungs, and air rushes in."},
    {"Quadriceps", MOVER, 133, "Straighten leg", "Your quadriceps, on the front of your thigh, straighten your knee."},
    {"Calf muscle", MOVER, 168, "Lift your heel", "Your calf muscle lifts your heel, so you can walk, run and jump."},
    {"Shoulder", MOVER, 45, nullptr, "Your shoulder is a ball and socket joint: it swings all round."},
    {"Elbow", MOVER, 82, nullptr, "Your elbow is a hinge joint. It bends one way, like a door."},
    {"Hip", MOVER, 114, nullptr, "Your hip is a ball and socket joint that carries your weight."},
    {"Knee", MOVER, 152, nullptr, "Your knee is a hinge joint, and the biggest joint you have."},
    {"Ankle", MOVER, 186, nullptr, "Your ankle lets your foot point up and down as you walk."},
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

constexpr const char* T = "True";
constexpr const char* F = "False";

constexpr Row ROWS[] = {
    // ---- 1. Your senses ----
    {1, EYES, "Which sense do your eyes give you?", {"Sight", "Hearing", "Smell", "Taste"},
     "The five main senses: sight, hearing, smell, taste and touch."},
    {1, EARS, "Which part of you do you hear with?", {"Ears", "Eyes", "Nose", "Tongue"},
     "Sound makes your eardrum, deep in your ear, shake very fast."},
    {1, NOSE, "What do you smell with?", {"Nose", "Ears", "Eyes", "Skin"},
     "Your nose can tell apart thousands of different smells."},
    {1, TONGUE, "What do you taste with?", {"Tongue", "Nose", "Ears", "Eyes"},
     "Your tongue is covered in thousands of tiny taste buds."},
    {1, SKIN, "Which sense does your skin give you?", {"Touch", "Sight", "Smell", "Hearing"},
     "Skin feels hot, cold, soft, rough, and when something hurts."},
    {1, NONE, "How many main senses do people have?", {"Five", "Three", "Seven", "Ten"},
     "Sight, hearing, smell, taste and touch are the five main senses."},
    {1, NOSE, "Why does food taste dull when you have a cold?",
     {"Nose is blocked", "Tongue is asleep", "Ears are full", "Eyes are shut"},
     "Much of what we call taste is really smell, from your nose."},
    {1, EYES, "Which part of your eye lets the light in?",
     {"The pupil", "The eyelash", "The eyebrow", "The eyelid"},
     "Your pupil is the black dot. It grows bigger in the dark."},
    {1, EARS, "Which part of you helps you keep your balance?",
     {"Inner ear", "Nose", "Tongue", "Elbow"},
     "Liquid in your inner ear tells your brain which way is up."},
    {1, BRAIN, "What carries messages from your senses to your brain?",
     {"Nerves", "Bones", "Hair", "Muscles"},
     "Nerves are like wires that carry messages very fast."},
    {1, EYES, "What sweeps dust away from your eyes?", {"Eyelashes", "Teeth", "Nails", "Ears"},
     "Blinking and your eyelashes keep dust out of your eyes."},

    // ---- 2. What organs do ----
    {2, HEART, "What is an organ?",
     {"Part with a job", "A kind of bone", "A blood cell", "A kind of food"},
     "An organ is a body part with a special job, like your heart."},
    {2, LIVER, "Which is the biggest organ inside you?", {"Liver", "Heart", "Stomach", "Brain"},
     "Your liver is the biggest organ inside you, with hundreds of jobs."},
    {2, SKIN, "Which is your body's biggest organ of all?", {"Skin", "Liver", "Heart", "Lungs"},
     "Skin covers all of you, and new skin grows all the time."},
    {2, BRAIN, "Which organ uses about a fifth of your energy?",
     {"Brain", "Bladder", "Skin", "Kidneys"},
     "Your brain is small, but it uses about a fifth of your energy."},
    {2, HEART, "Your heart sits in your chest, tipped to which side?",
     {"The left", "The right", "The back", "The top"},
     "Your heart is near the middle of your chest, tipped to the left."},
    {2, HEART, "About how big is your heart?", {"Your fist", "Your head", "A pea", "A melon"},
     "Your heart is about the size of your fist, and grows as you do."},
    {2, LUNGS, "How many lungs do you have?", {"Two", "One", "Three", "Four"},
     "Your left lung is a little smaller, to make room for your heart."},
    {2, KIDNEYS, "How many kidneys do most people have?", {"Two", "One", "Four", "Six"},
     "One healthy kidney can do the work of two if it has to."},
    {2, NONE, "What do all your organs need to work?",
     {"Oxygen and food", "Only water", "Sunlight", "Nothing"},
     "Your blood brings every organ oxygen and goodness from food."},

    // ---- 3. Where organs are ----
    {3, BRAIN, "Which organ is inside your head?", {"Brain", "Heart", "Liver", "Stomach"},
     "Your brain sits safe inside your skull, cushioned by liquid."},
    {3, LUNGS, "Which organs fill most of your chest?", {"Lungs", "Kidneys", "Intestines", "Bladder"},
     "Your two lungs fill most of your chest, round your heart."},
    {3, KIDNEYS, "Where are your kidneys?",
     {"In your back", "In your head", "In your neck", "In your legs"},
     "Your kidneys sit towards your back, just under your ribs."},
    {3, STOMACH, "Where is your stomach?",
     {"Under your ribs", "In your neck", "In your head", "In your knee"},
     "Your stomach is higher than you might think: under your ribs."},
    {3, LIVER, "Which organ is under your ribs on the right?", {"Liver", "Heart", "Bladder", "Brain"},
     "Your liver is tucked under your ribs on your right side."},
    {3, FOOD_PIPE, "Which tube takes food from your mouth to your stomach?",
     {"Food pipe", "Windpipe", "Vein", "Tendon"},
     "Your food pipe sits just behind your windpipe, in your neck."},
    {3, BLADDER, "Which organ sits lowest in your belly?", {"Bladder", "Heart", "Lungs", "Brain"},
     "Your bladder sits low down at the front, inside your pelvis."},
    {3, WINDPIPE, "Where is your windpipe?",
     {"In your neck", "In your belly", "In your arm", "In your leg"},
     "You can feel the rings of your windpipe at the front of your neck."},
    {3, HEART, "Your heart and lungs are in your...?", {"Chest", "Belly", "Head", "Neck"},
     "Your chest holds your heart and lungs, safe inside your ribs."},
    {3, INTESTINES, "Your intestines are in your...?", {"Belly", "Chest", "Head", "Neck"},
     "Your belly is the home of your intestines, coiled up tight."},
    {3, SPINAL_CORD, "Where is your spinal cord?",
     {"Inside the spine", "In your stomach", "In your arm", "Under your nails"},
     "Your spinal cord runs down a tunnel through the bones of your spine."},

    // ---- 4. Bones by name ----
    {4, NONE, "About how many bones are in a full-grown body?", {"206", "26", "2,060", "60"},
     "You were born with about 300 bones. Some join up as you grow."},
    {4, FEMUR, "Which is the longest bone in your body?",
     {"Femur", "Rib", "Kneecap", "Jawbone"},
     "Your femur, in your thigh, is one of your strongest bones too."},
    {4, EARS, "Where is the smallest bone in your body?",
     {"In your ear", "In your toe", "In your nose", "In your finger"},
     "The stirrup bone in your ear is smaller than a grain of rice."},
    {4, EARS, "What is the smallest bone called?",
     {"Stirrup", "Kneecap", "Jawbone", "Rib"},
     "The stirrup, deep in your ear, helps pass sounds to your brain."},
    {4, RIBS, "How many ribs do you have?", {"24", "12", "6", "100"},
     "You have 24 ribs, 12 on each side, round your heart and lungs."},
    {4, SPINE, "What are the bones of your spine called?",
     {"Vertebrae", "Ribs", "Knuckles", "Kneecaps"},
     "Your spine has 33 vertebrae, stacked like a tower of rings."},
    {4, HAND, "How many bones are in each of your hands?", {"27", "5", "10", "100"},
     "More than a quarter of all your bones are in your hands."},
    {4, FOOT, "Where are more than half of your bones?",
     {"Hands and feet", "Your head", "Your back", "Your chest"},
     "Your hands and feet hold 106 of your 206 bones."},
    {4, SHIN, "Which bone is at the front of your lower leg?",
     {"Shin bone", "Femur", "Kneecap", "Collarbone"},
     "Your shin bone is just under the skin, so a knock there hurts."},
    {4, COLLARBONE, "Which bone runs from your neck to your shoulder?",
     {"Collarbone", "Shin bone", "Femur", "Kneecap"},
     "Your collarbone is one of the bones most often broken in a fall."},
    {4, KNEECAP, "What is another name for your kneecap?", {"Patella", "Femur", "Tibia", "Ulna"},
     "Your patella sits in front of your knee joint like a shield."},
    {4, FOREARM, "What are the two bones of your forearm?",
     {"Radius and ulna", "Tibia and fibula", "Ribs and spine", "Skull and jaw"},
     "The radius is on the thumb side, the ulna on the little finger side."},
    {4, SHIN, "What are the two bones of your lower leg?",
     {"Tibia and fibula", "Radius and ulna", "Ribs and spine", "Skull and jaw"},
     "The tibia is the thick shin bone; the fibula is the thin one."},

    // ---- 5. What bones do ----
    {5, SPINE, "What is your spine made of?",
     {"Many small bones", "One long bone", "Soft muscle", "Skin"},
     "Soft pads between the bones let you bend over and twist."},
    {5, FEMUR, "What is inside many of your bones?", {"Marrow", "Air", "Sand", "Water"},
     "Soft marrow inside bones makes new blood cells every day."},
    {5, FEMUR, "Which food helps keep your bones strong?",
     {"Milk and cheese", "Sweets", "Fizzy drinks", "Candy floss"},
     "Calcium in milk, cheese and green leaves builds strong bones."},
    {5, SPINE, "What is your skeleton for?",
     {"Holding you up", "Digesting food", "Seeing", "Smelling"},
     "Your skeleton holds you up, keeps you safe and lets you move."},
    {5, FEMUR, "True or false: your bones are alive.", {T, F, "", ""},
     "Bones are alive: they grow, and they can mend when they break."},
    {5, SKULL, "What kind of bones make up your skull?",
     {"Flat bones", "Long bones", "Short bones", "Soft bones"},
     "Flat bones, like your skull and ribs, protect what is inside."},
    {5, FEMUR, "What kind of bones are in your arms and legs?",
     {"Long bones", "Flat bones", "Short bones", "Soft bones"},
     "Long bones, like your femur, work as levers when you move."},
    {5, HAND, "Which of these are short bones?",
     {"Wrist bones", "Femur", "Ribs", "Skull"},
     "Short bones, like those in your wrist, are about as wide as long."},
    {5, SPINE, "What kind of bones are in your spine?",
     {"Odd-shaped bones", "Long bones", "Flat bones", "Short bones"},
     "Vertebrae are odd-shaped bones, with points for muscles to hold."},
    {5, FEMUR, "What makes your bones hard?", {"Calcium", "Sugar", "Water", "Air"},
     "Calcium makes bones hard; inside, they are light like a honeycomb."},
    {5, FOREARM, "What happens when a bone breaks?",
     {"It can mend", "It stays broken", "It falls out", "It turns soft"},
     "New bone grows across the break; a cast holds it still meanwhile."},
    {5, FEMUR, "What helps your bones grow strong?",
     {"Running, jumping", "Sitting all day", "Sweets", "Fizzy drinks"},
     "Bones grow stronger when you run, jump and climb."},
    {5, KNEE, "Where two bones meet, what is there?", {"A joint", "A vein", "A nail", "A tooth"},
     "A joint lets two bones move against each other without wearing out."},

    // ---- 6. Muscles and moving ----
    {6, BICEPS, "About how many muscles do you have?",
     {"Over 600", "About 6", "About 60", "Over 6,000"},
     "You have over 600 muscles, and they move every part of you."},
    {6, HEART, "Which muscle never stops working?", {"Heart", "Biceps", "Tongue", "Calf"},
     "Your heart is a muscle that works all your life with no rest."},
    {6, BICEPS, "True or false: muscles can only pull, not push.", {T, F, "", ""},
     "Muscles work in pairs: one pulls to bend, one to straighten."},
    {6, BICEPS, "Which muscle straightens your arm?", {"Triceps", "Biceps", "Calf", "Tongue"},
     "Biceps bends your arm and triceps straightens it: a team of two."},
    {6, ANKLE, "What joins a muscle to a bone?", {"Tendon", "Nerve", "Vein", "Nail"},
     "Your Achilles tendon joins your calf muscle to your heel."},
    {6, KNEE, "What joins one bone to another at a joint?",
     {"Ligament", "Tendon", "Nerve", "Vein"},
     "Ligaments are strong straps that hold your joints together."},
    {6, KNEE, "What is a joint?",
     {"Where bones meet", "A kind of muscle", "A blood tube", "A bone"},
     "Joints let you bend. Without them you would be stiff as a board."},
    {6, KNEE, "Which kind of joint is your knee?",
     {"Hinge", "Ball and socket", "Fixed", "Pivot"},
     "A hinge joint bends one way, like a door opening and shutting."},
    {6, SHOULDER, "Which joint lets your arm swing round in a circle?",
     {"Shoulder", "Elbow", "Knee", "Knuckle"},
     "In a ball and socket joint, a round end turns in a cup."},
    {6, HIP, "Which is your biggest muscle?",
     {"Gluteus maximus", "Biceps", "Triceps", "Tongue"},
     "Your gluteus maximus is in your bottom: you sit on it."},
    {6, BICEPS, "What helps your muscles grow strong?",
     {"Exercise", "Sitting still", "Sweets", "Staying up late"},
     "Running, climbing and playing make your muscles stronger."},
    {6, NONE, "What do muscles need to move you?",
     {"Energy from food", "Cold water", "Sunglasses", "Noise"},
     "Food gives muscles energy, and blood brings it to them."},
    {6, NONE, "Which muscles move when you smile?",
     {"Face muscles", "Leg muscles", "Back muscles", "Arm muscles"},
     "Your face has lots of small muscles to make every expression."},

    // ---- 7. Breathing ----
    {7, LUNGS, "What gas do you need from the air you breathe?",
     {"Oxygen", "Carbon dioxide", "Helium", "Smoke"},
     "Every part of you needs oxygen, and your blood carries it there."},
    {7, LUNGS, "What waste gas do you breathe out?",
     {"Carbon dioxide", "Helium", "Hydrogen", "Smoke"},
     "Plants take in the carbon dioxide that you breathe out."},
    {7, LUNGS, "Where does the air go when you breathe in?",
     {"Your lungs", "Your stomach", "Your bones", "Your ears"},
     "Air goes down your windpipe and fills your lungs."},
    {7, LUNGS, "What are the tiny air bags in your lungs called?",
     {"Air sacs", "Air tubes", "Blood cells", "Taste buds"},
     "Millions of tiny air sacs pass oxygen into your blood."},
    {7, DIAPHRAGM, "What moves down when you breathe in?",
     {"Your diaphragm", "Your skull", "Your knees", "Your tongue"},
     "Your diaphragm flattens and pulls down, so air rushes in."},
    {7, LUNGS, "About how many breaths do you take a minute at rest?",
     {"About 20", "About 2", "About 200", "About 1,000"},
     "You breathe faster when you run, to bring in more oxygen."},
    {7, NOSE, "What cleans the air you breathe in?",
     {"Nose hairs", "Teeth", "Toenails", "Eyebrows"},
     "Hairs and sticky mucus in your nose catch dust and germs."},
    {7, LUNGS, "What happens to your breathing when you run?",
     {"It gets faster", "It stops", "It gets slower", "Nothing"},
     "Busy muscles need more oxygen, so you breathe faster and deeper."},
    {7, BRAIN, "True or false: you can hold your breath for a short while.", {T, F, "", ""},
     "You can, but soon your brain makes you breathe again."},
    {7, BRAIN, "True or false: you keep breathing while you are asleep.", {T, F, "", ""},
     "Your brain keeps you breathing all night without you thinking."},
    {7, NONE, "Which gas do plants give us?", {"Oxygen", "Smoke", "Helium", "Steam"},
     "Plants make oxygen, and we breathe out carbon dioxide for them."},
    {7, LUNGS, "What does smoking do to your lungs?",
     {"Harms them", "Helps them", "Cleans them", "Nothing"},
     "Smoke damages the air sacs in your lungs, so they work less well."},
    {7, TONGUE, "How can you breathe when your nose is blocked?",
     {"Through mouth", "Through ears", "Through eyes", "Through skin"},
     "Air can come in through your mouth as well as your nose."},

    // ---- 8. Heart and blood ----
    {8, HEART, "Which tubes carry blood away from your heart?",
     {"Arteries", "Veins", "Nerves", "Tendons"},
     "Arteries carry blood out; veins bring it back to the heart."},
    {8, HEART, "Which tubes bring blood back to your heart?",
     {"Veins", "Arteries", "Nerves", "Windpipe"},
     "Veins look blue through skin, but your blood is always red."},
    {8, HEART, "What do red blood cells carry?", {"Oxygen", "Germs", "Sound", "Bone"},
     "Red blood cells pick up oxygen in your lungs and drop it off."},
    {8, NONE, "What do white blood cells do?",
     {"Fight germs", "Carry oxygen", "Make bones", "Help you see"},
     "When germs get in, your white blood cells hunt them down."},
    {8, SKIN, "What helps a cut stop bleeding?", {"Platelets", "Tears", "Hair", "Muscles"},
     "Platelets stick together in a plug, which becomes a scab."},
    {8, HEART, "Why does your heart beat faster when you run?",
     {"To bring oxygen", "To cool you down", "To make noise", "To mend bones"},
     "Busy muscles need more oxygen, so your heart pumps faster."},
    {8, NONE, "Where can you feel your pulse?",
     {"Your wrist", "Your hair", "Your nails", "Your teeth"},
     "Your pulse is your heartbeat pushing blood along an artery."},
    {8, HEART, "How many chambers does your heart have?", {"Four", "One", "Two", "Ten"},
     "Your heart has four rooms, called chambers, two on each side."},
    {8, HEART, "What stops blood flowing backwards in your heart?",
     {"Valves", "Bones", "Hairs", "Teeth"},
     "Valves are like one-way doors between the heart's chambers."},
    {8, HEART, "What does a heartbeat sound like?", {"Lub-dub", "Tick-tock", "Beep", "Splash"},
     "Lub-dub is the sound of your heart's valves snapping shut."},
    {8, NONE, "What are the tiniest blood vessels called?",
     {"Capillaries", "Arteries", "Veins", "Tendons"},
     "Capillaries are thinner than a hair, and reach every part of you."},
    {8, NONE, "What is the watery part of blood called?",
     {"Plasma", "Marrow", "Saliva", "Bile"},
     "Plasma is mostly water. It carries food and waste round you."},
    {8, FEMUR, "Where are new blood cells made?",
     {"Bone marrow", "Stomach", "Lungs", "Skin"},
     "Soft marrow inside your bones makes millions of new blood cells."},
    {8, LUNGS, "Where does your blood pick up oxygen?",
     {"In the lungs", "In the stomach", "In the bones", "In the skin"},
     "Blood goes from the heart to the lungs, takes oxygen, and goes back."},
    {8, KIDNEYS, "Where is waste cleaned out of your blood?",
     {"In the kidneys", "In the heart", "In the eyes", "In the hair"},
     "Your kidneys filter all your blood many times a day."},
    {8, NONE, "What colour is blood?", {"Red", "Blue", "Green", "Yellow"},
     "Blood is always red, and brightest when it is full of oxygen."},

    // ---- 9. Food and teeth ----
    {9, TONGUE, "Where does digestion start?", {"Mouth", "Stomach", "Liver", "Bladder"},
     "Chewing and saliva start breaking food down in your mouth."},
    {9, NONE, "What do your teeth do to food?",
     {"Cut and grind", "Clean it", "Cook it", "Freeze it"},
     "Front teeth bite and cut. Back teeth grind food small."},
    {9, NONE, "How many teeth can a full set have?",
     {"32", "12", "100", "6"},
     "Your first 20 teeth fall out, and up to 32 new ones grow in."},
    {9, STOMACH, "What does your stomach add to food?",
     {"Strong juices", "Air", "Sand", "Blood"},
     "Stomach juice is so strong that the stomach lines itself with slime."},
    {9, INTESTINES, "Where is most food taken into your blood?",
     {"Small intestine", "Large intestine", "Stomach", "Mouth"},
     "Tiny fingers called villi line it and soak up the goodness."},
    {9, INTESTINES, "What does your large intestine take back?",
     {"Water", "Oxygen", "Bones", "Blood"},
     "The large intestine soaks water back out of what is left."},
    {9, LIVER, "Which organ makes bile to help digest fat?",
     {"Liver", "Heart", "Lungs", "Kidneys"},
     "Bile from your liver breaks fat into tiny drops."},
    {9, WINDPIPE, "What stops food going down your windpipe?",
     {"Epiglottis", "Your teeth", "Your nose", "Your ribs"},
     "A little flap, the epiglottis, shuts when you swallow."},
    {9, INTESTINES, "Why is fibre good for you?",
     {"Helps food move", "Makes you taller", "Turns hair red", "Stops sneezes"},
     "Fibre in fruit, vegetables and beans keeps your gut working well."},
    {9, INTESTINES, "How long does food take to go all the way through you?",
     {"A day or two", "A minute", "A month", "A year"},
     "Food takes about one to three days to go all the way through."},
    {9, NONE, "Which teeth bite and cut?", {"Front teeth", "Back teeth", "Gums", "Tongue"},
     "Your front teeth, the incisors, have sharp edges for biting."},
    {9, NONE, "What are your big flat back teeth called?",
     {"Molars", "Incisors", "Fangs", "Gums"},
     "Molars have wide tops that grind food into small pieces."},
    {9, NONE, "What is the hard outside of a tooth?", {"Enamel", "Marrow", "Skin", "Plastic"},
     "Enamel is the hardest thing in your body, harder than bone."},
    {9, NONE, "What makes holes in teeth?",
     {"Sugar and germs", "Water", "Milk", "Brushing"},
     "Germs feed on sugar and make acid that wears holes in teeth."},
    {9, TONGUE, "What is saliva for?", {"Wetting food", "Seeing", "Hearing", "Breathing"},
     "Saliva makes food soft and slippery, and starts to digest it."},
    {9, FOOD_PIPE, "What pushes food down your food pipe?",
     {"Muscles", "Your tongue", "Air", "Your teeth"},
     "Muscles squeeze food down in waves, even if you are upside down."},

    // ---- 10. Brain and nerves ----
    {10, BRAIN, "What does your brain do while you sleep?",
     {"Keeps working", "Switches off", "Falls out", "Shrinks"},
     "Your brain keeps your heart and breathing going, and sorts memories."},
    {10, BRAIN, "What carries messages between brain and body?",
     {"Nerves", "Veins", "Bones", "Hair"},
     "Nerve messages travel faster than a racing car."},
    {10, SPINAL_CORD, "What runs down your back inside your spine?",
     {"Spinal cord", "Windpipe", "Food pipe", "Femur"},
     "Your spinal cord is the main road for messages to and from the brain."},
    {10, SPINAL_CORD, "What is a fast move you do without thinking?",
     {"A reflex", "A memory", "A dream", "A habit"},
     "A reflex, like pulling away from heat, happens before you think."},
    {10, BRAIN, "Which part of your brain helps you balance?",
     {"Cerebellum", "Skull", "Spinal cord", "Eardrum"},
     "The cerebellum, at the back of your brain, keeps your moves smooth."},
    {10, BRAIN, "Which side of your brain moves your right hand?",
     {"The left side", "The right side", "The front", "The back"},
     "Each side of your brain looks after the other side of your body."},
    {10, BRAIN, "What helps you remember what you learn?",
     {"Practice", "Sweets", "Shouting", "Squinting"},
     "Practice and good sleep help your brain keep what you learn."},
    {10, BRAIN, "True or false: your brain itself can feel pain.", {F, T, "", ""},
     "The brain has no pain sensors; a headache comes from round it."},
    {10, BRAIN, "What does your brain use for fuel?",
     {"Sugar from food", "Air only", "Water only", "Light"},
     "Your brain runs on sugar from food and oxygen from your blood."},

    // ---- 11. Skin, hair, growing ----
    {11, SKIN, "What is the top layer of your skin called?",
     {"Epidermis", "Marrow", "Enamel", "Plasma"},
     "The epidermis is your outer skin, and it is always renewing."},
    {11, SKIN, "What gives your skin its colour?", {"Melanin", "Bile", "Plasma", "Saliva"},
     "Melanin gives skin, hair and eyes their colour."},
    {11, SKIN, "Why do you sweat?", {"To cool down", "To warm up", "To grow", "To see"},
     "Sweat dries on your skin, and that cools you down."},
    {11, NONE, "What are your nails made of?", {"Keratin", "Bone", "Enamel", "Muscle"},
     "Keratin is tough stuff, and your hair is made of it too."},
    {11, SKIN, "What makes goose bumps?",
     {"Tiny muscles", "Cold blood", "Your bones", "Sweat"},
     "Tiny muscles pull each hair up when you are cold or scared."},
    {11, SKIN, "What does a scab do?",
     {"Covers a cut", "Makes you itch", "Grows hair", "Holds sweat"},
     "A scab keeps germs out while new skin grows underneath."},
    {11, SKIN, "Where does each hair grow from?",
     {"A follicle", "A bone", "A vein", "A nail"},
     "Each hair grows from a tiny pit in your skin called a follicle."},
    {11, SKIN, "True or false: you have hair almost all over you.", {T, F, "", ""},
     "Most of it is fine and pale; palms and soles have none."},
    {11, FEMUR, "How does your body grow taller?",
     {"Bones get longer", "Skin stretches", "Hair grows", "Muscles shrink"},
     "Growth plates near the ends of long bones add new bone."},
    {11, BRAIN, "When do you grow the most?",
     {"While asleep", "While eating", "While reading", "Never"},
     "Your body makes most of its growth hormone while you sleep."},
    {11, NONE, "How many first teeth do you get?", {"20", "32", "10", "50"},
     "Your 20 first teeth fall out to make room for bigger ones."},
    {11, NONE, "What pushes a first tooth out?",
     {"A new tooth", "Your tongue", "Food", "Brushing"},
     "The new tooth grows underneath and pushes the old one out."},
    {11, NONE, "True or false: everybody grows at the same speed.", {F, T, "", ""},
     "Everybody grows at their own speed, and that is fine."},
    {11, NONE, "What do your fingerprints help you do?",
     {"Grip and feel", "Hear", "Breathe", "See"},
     "Fingerprints help you grip and feel, and nobody shares yours."},
    {11, SKIN, "About how often is your top layer of skin replaced?",
     {"Once a month", "Every day", "Once a year", "Never"},
     "Your top layer of skin is replaced about once a month."},
    {11, EYES, "What do your eyebrows do?",
     {"Keep sweat out", "Help you hear", "Help you smell", "Hold your hat"},
     "Eyebrows steer sweat and rain away from your eyes."},
    {11, SKIN, "What under your skin keeps you warm?",
     {"A layer of fat", "Your bones", "Your nails", "Your teeth"},
     "A layer of fat under your skin keeps you warm, like a blanket."},
    {11, SKIN, "What does sunshine help your skin make?",
     {"Vitamin D", "Sugar", "Bile", "Sweat"},
     "Sunshine helps your skin make vitamin D, which builds bones."},
    {11, SKIN, "True or false: your skin can mend itself.", {T, F, "", ""},
     "Small cuts heal on their own as new skin grows over them."},
    {11, SKIN, "Where is your skin thickest?",
     {"Soles of feet", "Eyelids", "Lips", "Ears"},
     "Skin on your soles is thick; on your eyelids it is the thinnest."},

    // ---- 12. Staying healthy ----
    {12, NONE, "When should you wash your hands?",
     {"Before eating", "Once a year", "Never", "Only at night"},
     "Washing with soap for 20 seconds gets germs off your hands."},
    {12, BRAIN, "Why do you need sleep?",
     {"To rest and grow", "To get thirsty", "To make noise", "To stay cold"},
     "While you sleep, your body grows and your brain sorts your day."},
    {12, NONE, "What is the best drink when you are thirsty?",
     {"Water", "Fizzy drink", "Syrup", "Milkshake"},
     "Your body is more than half water, so drink when you are thirsty."},
    {12, NONE, "How long should you brush your teeth?",
     {"Two minutes", "Two seconds", "Two hours", "Ten seconds"},
     "Brush twice a day, for two minutes, to keep your teeth healthy."},
    {12, NONE, "Which food gives you the most vitamins?",
     {"Fruit and veg", "Sweets", "Fizzy drinks", "Candy floss"},
     "Fruit and vegetables of many colours give you many vitamins."},
    {12, SKIN, "What helps stop the sun burning your skin?",
     {"Sun cream", "Glitter", "Cold water", "Perfume"},
     "Sun cream, a hat and shade stop the sun burning your skin."},
    {12, SPINE, "True or false: you are a little taller in the morning.", {T, F, "", ""},
     "In the day your spine squashes a little; at night it stretches."},
    {12, HEART, "True or false: your heart stops when you sneeze.", {F, T, "", ""},
     "A sneeze can change your heartbeat for a moment, but never stops it."},
    {12, SKIN, "True or false: you lose bits of skin all the time.", {T, F, "", ""},
     "You lose thousands of tiny skin flakes a minute, and new skin grows."},
    {12, BRAIN, "True or false: you use only a tenth of your brain.", {F, T, "", ""},
     "That is a myth. You use all of your brain, just not all at once."},
    {12, NONE, "True or false: the hair you can see is alive.", {F, T, "", ""},
     "Hair and nails you can see are not alive, so cutting them is fine."},
    {12, HEART, "True or false: blood is blue inside your veins.", {F, T, "", ""},
     "Blood is always red. Veins only look blue through your skin."},
    {12, NOSE, "What should you do when you sneeze?",
     {"Use a tissue", "Sneeze on food", "Hold your nose", "Shout"},
     "Catch a sneeze in a tissue or your elbow to keep germs in."},
    {12, HEART, "Which of these is good exercise?",
     {"Riding a bike", "Watching TV", "Sleeping all day", "Eating cake"},
     "An hour of active play a day keeps your heart and muscles strong."},
    {12, SKIN, "What does your body do when you are cold?",
     {"Shivers", "Sweats", "Yawns", "Burps"},
     "Shivering muscles make heat to warm you up."},
    {12, BRAIN, "How much sleep does a growing body need?",
     {"About 10 hours", "About 2 hours", "About 20 hours", "None at all"},
     "Growing bodies need lots of sleep: about 9 to 12 hours a night."},
    {12, NONE, "Which is the healthiest snack?",
     {"An apple", "Sweets", "Crisps", "A fizzy drink"},
     "Fruit gives you vitamins and fibre along with its sugar."},
    {12, NONE, "What does washing your hands get rid of?",
     {"Germs", "Bones", "Muscles", "Freckles"},
     "Soap breaks up germs so the water can wash them away."},
    {12, SKULL, "Why wear a helmet on a bike?",
     {"Guard your head", "Keep hair dry", "Look taller", "Hear better"},
     "A helmet guards your skull and the brain inside it."},
    {12, HEART, "What does exercise do for your heart?",
     {"Makes it strong", "Makes it smaller", "Stops it", "Nothing"},
     "Your heart is a muscle, so exercise makes it stronger."},
    {12, BICEPS, "Which food helps build muscles?",
     {"Beans and eggs", "Sweets", "Fizzy drinks", "Candy floss"},
     "Protein in beans, eggs, fish and meat builds and mends muscles."},
    {12, NONE, "What should you do if you feel ill?",
     {"Tell someone", "Hide it", "Run fast", "Eat sweets"},
     "Always tell someone who looks after you when you feel unwell."},
    {12, HEART, "True or false: your heart beats over 100,000 times a day.", {T, F, "", ""},
     "Your heart beats about once a second or faster, day and night."},
    {12, EYES, "True or false: you blink thousands of times a day.", {T, F, "", ""},
     "You blink about 15 times a minute, to keep your eyes clean and wet."},
    {12, STOMACH, "True or false: your stomach makes a new lining every few days.", {T, F, "", ""},
     "A fresh lining every few days stops your stomach digesting itself."},
    {12, NONE, "Which drink is kindest to your teeth?",
     {"Water", "Fizzy drink", "Syrup", "Cola"},
     "Water has no sugar, so it cannot feed the germs on your teeth."},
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
    {6, "Moving your arm", 5, {"Brain", "Nerve", "Muscle", "Tendon", "Bone"},
     {"brain", "nerve", "muscle", "tendon", "bone"}, {BRAIN, NONE, BICEPS, NONE, HUMERUS},
     "Brain to nerve to muscle; the muscle pulls a tendon, the tendon a bone."},
    {7, "Breathing in", 5, {"Nose", "Windpipe", "Air tubes", "Air sacs", "Blood"},
     {"nose", "windpipe", "air tubes", "air sacs", "blood"}, {NOSE, WINDPIPE, LUNGS, LUNGS, HEART},
     "Nose, windpipe, air tubes, air sacs; then oxygen goes into your blood."},
    {8, "As blood goes round", 4, {"Heart", "Arteries", "Body", "Veins", ""},
     {"heart", "arteries", "body", "veins", ""}, {HEART, HEART, NONE, HEART, NONE},
     "Your heart pumps blood out in arteries; veins bring it back again."},
    {9, "On food's journey", 5, {"Mouth", "Food pipe", "Stomach", "Small intestine", "Large intestine"},
     {"mouth", "food pipe", "stomach", "small intestine", "large intestine"},
     {TONGUE, FOOD_PIPE, STOMACH, INTESTINES, INTESTINES},
     "Mouth, food pipe, stomach, small intestine, large intestine."},
    {10, "Light into your eye", 5, {"Pupil", "Lens", "Retina", "Optic nerve", "Brain"},
     {"pupil", "lens", "retina", "optic nerve", "brain"}, {EYES, EYES, EYES, BRAIN, BRAIN},
     "Pupil, lens, retina; then the optic nerve tells your brain."},
    {10, "Sound into your ear", 5, {"Ear flap", "Ear canal", "Eardrum", "Ear bones", "Cochlea"},
     {"ear flap", "ear canal", "eardrum", "ear bones", "cochlea"}, {EARS, EARS, EARS, EARS, EARS},
     "Flap, canal, eardrum, tiny bones, cochlea; then a nerve to the brain."},
    {10, "A touch message", 4, {"Skin", "Nerve", "Spinal cord", "Brain", ""},
     {"skin", "nerve", "spinal cord", "brain", ""}, {SKIN, NONE, SPINAL_CORD, BRAIN, NONE},
     "A touch sensor in your skin sends its message up to your brain."},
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

/* A question as the screen shows it. options[0] is the answer; `count` is 4,
 * or 2 for true or false. `part` is lit on the body -- from the start when
 * `showFirst` (the question is which part it is), else once answered. */
struct Question {
    char text[TEXT_MAX];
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

inline void makeQuestion(uint8_t level, uint16_t item, uint32_t seed, Question& q);

/* Question `item` of `level` (item < poolSize(level)). */
inline void make(uint8_t level, uint16_t item, uint32_t seed, Question& q) {
    makeQuestion(level, item, seed, q);
    q.skeleton = skeletonLevel(clampLevel(level)) || onSkeleton(q.part);
}

inline void makeQuestion(uint8_t level, uint16_t item, uint32_t seed, Question& q) {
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
                snprintf(q.text, TEXT_MAX, "%s", ROWS[i].question);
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
        makeQuestion(level, 0, seed, q);
        return;
    }
    uint8_t g = static_cast<uint8_t>((item - rows) % gen);
    const Plan& plan = PLANS[level - 1];

    /* Where is it: the part lit, its three nearest neighbours of its kind. */
    if (plan.whereKind != NO_KIND) {
        const uint8_t n = kindCount(plan.whereKind);
        if (g < n) {
            static constexpr const char* ASK[4] = {
                "Which sense organ is lit up on the body?", "Which organ is lit up on the body?",
                "Which bone is lit up on the body?", "Which muscle or joint is lit up?"};
            const uint8_t ans = kindPart(plan.whereKind, g);
            uint8_t wrong[3];
            detail::nearest(plan.whereKind, ans, false, wrong);
            snprintf(q.text, TEXT_MAX, "%s", ASK[plan.whereKind]);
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
            char a[OPTION_MAX];
            if (askJob) {
                detail::withFirst(a, sizeof(a), PARTS[ans].name, false);
                snprintf(q.text, TEXT_MAX, "What is the job of your %s?", a);
                snprintf(q.options[0], OPTION_MAX, "%s", PARTS[ans].job);
                for (uint8_t o = 0; o < 3; ++o) snprintf(q.options[o + 1], OPTION_MAX, "%s", PARTS[wrong[o]].job);
            } else {
                detail::withFirst(a, sizeof(a), PARTS[ans].job, false);
                snprintf(q.text, TEXT_MAX, "Which part's job is to %s?", a);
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
            snprintf(q.text, TEXT_MAX, "%s, what comes after the %s?", j.intro, j.lower[g]);
        } else {
            const uint8_t x = static_cast<uint8_t>(g - half + 1);
            ans = static_cast<uint8_t>(x - 1);
            snprintf(q.text, TEXT_MAX, "%s, what comes just before the %s?", j.intro, j.lower[x]);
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
    makeQuestion(level, 0, seed, q);
}

}  // namespace HumanBodyCourse
