# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Ready stories, each with more than one ending. Taken in by ready.py.

number | what happens | picture | what to do > where to, up to two; none is an end."""

from .ready import _rows, _set


def _story(text):
    scenes = []
    for n, said, picture, *choices in _rows(text):
        scene = {"n": int(n), "text": said, "choices": [{"say": s.strip(), "to": int(to)} for s, to in (c.split(">") for c in choices if c)]}
        if picture:
            scene["picture"] = picture
        scenes.append(scene)
    return {"scenes": scenes}


_set("lost penguin", "The Lost Penguin", "penguin story, story about a lost penguin, story about a penguin", story=_story("""
1 | A little penguin wakes up on a piece of ice. The others are gone. | penguin | Swim after them > 2 | Wait and call > 3
2 | The water is cold and wide. A whale swims beside him. | whale | Ask the whale > 4 | Swim on alone > 5
3 | He calls and calls. Only a seal looks up. | seal | Ask the seal > 4 | Call once more > 6
4 | "I saw them," says the friend. "Hold on to me!" | | Hold on tight > 7 | I can do it alone > 5
5 | He swims until he is tired. There is an island. | island | Rest there > 8 | Climb up and look > 7
6 | Far away, somebody calls back! | snowflake | Run to them > 7 | Stay where he is > 8
7 | There they are! All the penguins make a warm circle round him. | penguin
8 | Night comes. He is alone, but he is safe. Tomorrow he will look again. | moon
"""))
_set("lost puppy", "The Lost Puppy", "puppy story, story about a lost puppy, lost dog, adventure about a lost puppy", story=_story("""
1 | A puppy sits in the rain. He has a collar with a name on it. | dog | Read the name > 2 | Give him food > 3
2 | It says "Biscuit". There is a house number too, but it is hard to read. | house | Try number 6 > 4 | Try number 9 > 5
3 | He eats it all and wags his tail. Then he runs off! | bone | Run after him > 5 | Let him go > 6
4 | Nobody here has a dog. The puppy looks at the house across the road. | door | Cross with him > 5 | Ask for help > 7
5 | A door opens. "Biscuit!" The puppy jumps up. He is home. | door
6 | You never see him again. You hope that he found his way. | rain_cloud
7 | You ask an adult to phone the vet. They find his family by evening. | dog
"""))
_set("strange house", "The Strange House", "haunted house, spooky tale, spooky story, which door, strange house, door to open",
     story=_story("""
1 | You wake up in a strange house. There are two doors. | door | The red door > 2 | The small door > 3
2 | A room full of clocks. They all stop as you come in. | clock | Wind one up > 4 | Go back > 3
3 | You crawl into a dark room. Two eyes look at you. | | Switch on your torch > 5 | Say hello > 6
4 | The clocks sing! A wall opens and there is the garden. | flowers | Go out > 7 | Listen some more > 8
5 | It is only a cat, and behind her is an open door. | cat | Go through it > 7 | Stroke the cat > 6
6 | The little ghost of the house is glad of a friend. You have tea together. | ghost
7 | You are outside in the sun. When you look back, the house is gone. | sun
8 | You fall asleep to the song, and wake up in your own bed. | bed
"""))
_set("who took the cake", "Who Took the Cake", "detective, detective story, find out who took, mystery, took the cake", story=_story("""
1 | The birthday cake is gone! You are the detective. There are crumbs on the floor. | cake | Follow the crumbs > 2 | Ask the cook > 3
2 | The crumbs go to the garden. There are small paw prints too. | bread | Follow the prints > 4 | Look in the shed > 5
3 | "I left the door open," says the cook. "I heard a bark." | person | Look for the dog > 4 | Look at the door > 2
4 | There is the dog, with cream on his nose! | dog | Be cross with him > 6 | Laugh > 7
5 | The shed is full of balloons. It is a surprise party, and you found it too early! | balloon
6 | He hides under the table. The case is closed, but nobody is happy. | dog
7 | Everybody laughs with you. You all bake a new cake together. | cake
"""))
_set("camping trip", "The Camping Trip", "camping, camping adventure, camping story, tent", story=_story("""
1 | You put up the tent by the forest. Then you hear a noise. | tent | Look outside > 2 | Stay in the tent > 3
2 | A hedgehog has found your apple. | hedgehog | Leave it to him > 4 | Pack the food away > 5
3 | The noise stops. Now you hear water. Is it raining? | rain_cloud | Look outside > 5 | Sleep > 6
4 | He comes back with his whole family. You watch them until it is dark. | hedgehog
5 | The sky is full of stars. One of them falls. | star | Make a wish > 7 | Go to sleep > 6
6 | In the morning everything is wet, and you laugh about it all the way home. | puddle
7 | You tell nobody what you wished. That is how it comes true. | star
"""))
_set("space quest", "The Space Quest", "quest in space, space story, space adventure, story in space", story=_story("""
1 | Your rocket has fuel for one more stop. | rocket | The red planet > 2 | The ringed planet > 3
2 | It is dusty here. A little alien waves at you. | alien | Wave back > 4 | Hide in the rocket > 5
3 | The rings are made of ice. It sparkles everywhere. | planet | Take some ice > 6 | Fly through > 5
4 | She shows you a cave full of fuel. Now you can fly wherever you like! | alien
5 | The engine coughs. You are out of fuel, but a space ship is near. | ufo | Send a signal > 7 | Repair it yourself > 6
6 | Ice is water, and water makes fuel. You did it! You fly home. | rocket
7 | They pull you home. You wave to the stars all the way. | star
"""))
_set("lonely dragon", "The Lonely Dragon", "story about a dragon, dragon is lonely, lonely dragon, dragon story, story quiz about dragons",
     story=_story("""
1 | A dragon lives on the hill. Everybody is afraid of him. | dragon | Go up and knock > 2 | Write him a letter > 3
2 | He opens the door. He has been crying. | dragon | Ask why > 4 | Run away > 5
3 | He writes back: "Nobody ever wrote to me before!" | paper | Visit him > 4 | Write again > 6
4 | "I have no friends," he says. "They fear my fire." | fire | Have him light the lamps > 7 | Tell him to stop > 5
5 | The hill is quiet again. You think about him all evening. | moon
6 | You write to each other every week. He draws you pictures. | dragon
7 | Now the whole village is bright at night, and nobody is afraid of him. | lamp
"""))
_set("the knight", "The Knight's Choice", "knight, what the knight does next, story about a knight, castle story, princess story",
     story=_story("""
1 | A knight comes to a river. The bridge is broken. | castle | Mend the bridge > 2 | Swim across > 3
2 | An old man thanks him and gives him a key. | key | Go to the castle > 4 | Give the key back > 5
3 | His armour is heavy. A fisher pulls him out. | boat | Say thank you > 4 | Hurry on > 6
4 | The castle door is locked, and somebody is singing inside. | castle | Knock > 7 | Go round the back > 6
5 | "You are honest," says the old man. He was the king! You are asked to supper. | crown
6 | He gets lost in the forest. It is a long way home. | forest
7 | The princess opens. She had only shut the door because of the wind. They have tea. | crown
"""))
