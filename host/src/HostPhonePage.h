// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

#pragma once

/*
 * The page a phone shows: a remote (the d-pad, OK, Home, the next tab and
 * the page keys) and party mode (a name, a buzzer, then four answers).
 *
 * Self-contained: no script, font, image or style from anywhere else, so it
 * works on a hotspot with no internet behind it and asks nothing of any
 * other server. The token a phone is given is kept in its localStorage so a
 * reload takes the same seat; nothing else is stored, and the name typed is
 * sent only to the console. Text from the console is put on the page with
 * textContent, never as markup, since one player's name is shown on the
 * others' phones.
 *
 * Phone to console, one line per message:
 *   hello <token> <key>  on connecting; 0 for either it has none. The key is
 *                        what "pair" gave it, in hex; a known one takes the remote
 *   pair <dddd>          the four-digit code on the TV, for the remote. Until a
 *                        phone has typed it, key, text, del, enter and t are dropped
 *   key <k> 1|0          a remote key pressed or let go: up down left right ok home tab prev next
 *   text <chars>         typed on the phone: each a press of that key on the screen's keyboard
 *   del | enter          the screen keyboard's DEL, and its JOIN or OK
 *   t d <x> <y> | t u    the touch pad: a finger at x, y (0..1000 across and down the screen), lifted
 *   name <text>          join party mode as <text>
 *   say yes|no           the answer to the question a state asks of the remote
 *   party 1|0            start or end party mode
 *   show                 put the join code on the TV for a late player
 *   buzz                 this round's buzzer
 *   answer <0..3>        the answer in that corner: top left, top right, bottom left, bottom right
 *   pick <id>|list       choose a party game (the leader), or show the list
 *   start | next | end   start the chosen game, move a round on, end it (the leader)
 *   g <verb> <arg>       a move in the party game up: pin <lon> <lat>, d <start> <pen> <x y...>,
 *                        clear, guess <text>, fake <text>, vote <n>, letter <a..z>,
 *                        opt <0..3>, side <0|1>, name <text>
 * Console to phone: JSON, {"t":"you",...} once, {"t":"state",...} on every
 * change -- its "stage" is the party game's view for this phone, "paired"
 * whether it has the remote, and "pairWait" and "pinWait" the seconds left of
 * a wait after three wrong codes or PINs -- {"t":"note","text":...} for a word
 * to this phone alone, {"t":"paired","key":...} when its code was right and
 * {"t":"pair","r":"wrong"|"wait"} when not. The code itself never comes here.
 * A state's "ask" is a question of the console's screen, to the remote alone
 * ("title", "text", "yes", "no"). {"t":"moving","title":...,"steps":[...]}
 * comes right before the console leaves the network this phone is on.
 *
 * Words: what the page says itself goes through t() or tf() and is in its
 * table T for every language the console has (tools/check_phone_page.py
 * fails on one missing); what the console sends -- titles, how-to, prompts,
 * a game's "line", "turn" and "result" -- is already in its language, as
 * UTF-8, and is shown as it comes.
 *
 * The map is /map.svg, the console's own; the spelling bee's word is spoken
 * by the phone's own voice, and only one the phone has without a network.
 */

namespace HostPhoneServer {

static const char PAGE[] = R"PAGE(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta name="theme-color" content="#1b2230">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<title>Braino!</title>
<style>
:root{--bg:#10141c;--surface:#1b2230;--panel:#2a3446;--bar:#1b2230;--barText:#eef2f8;--text:#eef2f8;--muted:#9aa6b8;--line:#2a3446;
--acc:#3a6fd8;--onAcc:#fff;--ok:#3cc46a;--err:#d8433a;--warn:#f5b82e;--onWarn:#10141c;--r:16px;--pill:999px;--round:50%;color-scheme:dark}
*{box-sizing:border-box;-webkit-user-select:none;user-select:none;-webkit-tap-highlight-color:transparent}
body{margin:0;font:18px system-ui,sans-serif;background:var(--bg);color:var(--text);touch-action:manipulation}
header{display:flex;align-items:center;gap:10px;padding:10px 14px;background:var(--bar);color:var(--barText)}
#mark{width:104px;height:33px;flex:none;background:var(--barText);-webkit-mask:url(/mark.svg) center/contain no-repeat;mask:url(/mark.svg) center/contain no-repeat}
header #dot{margin-left:auto}
#dot{width:12px;height:12px;border-radius:6px;background:var(--err)}
#dot.on{background:var(--ok)}
nav{display:flex}
nav button{flex:1;padding:12px;border:0;background:var(--surface);color:var(--muted);font:inherit;border-bottom:3px solid transparent}
nav button.sel{color:var(--text);border-bottom-color:var(--warn)}
main{padding:14px}
.pad{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;max-width:360px;margin:0 auto}
.k{min-height:84px;border:0;border-radius:var(--r);background:var(--panel);color:var(--text);font:600 22px system-ui,sans-serif}
.k:active,.k.down{background:var(--warn);color:var(--onWarn)}
.ok{background:var(--acc);color:var(--onAcc)}
.row{display:flex;gap:10px;max-width:360px;margin:12px auto 0}
.row .k{flex:1;min-height:64px;font-size:18px}
.hide{display:none}
input{width:100%;padding:14px;font:inherit;border-radius:var(--r);border:2px solid var(--line);background:var(--bg);color:var(--text)}
.big{width:100%;min-height:200px;margin-top:12px;border:0;border-radius:var(--r);font:700 44px system-ui,sans-serif;background:var(--err);color:var(--text)}
.ans{display:grid;grid-template-columns:1fr 1fr;gap:12px;margin-top:12px}
.ans.hide{display:none}
.k.chip{display:flex;align-items:center;justify-content:center;border:2px solid var(--ok)}
.ans .k{min-height:130px;font-size:40px}
.wide{width:100%;margin-top:12px;min-height:56px}
p{color:var(--muted);margin:8px 0}
h2{margin:6px 0;font-size:22px}
#clock{margin:4px 0 12px}#clock b{display:block;min-height:26px;font-size:18px;font-variant-numeric:tabular-nums}
#clock i{display:block;height:12px;border-radius:var(--pill);background:var(--panel);overflow:hidden}
#clock u{display:block;height:100%;width:100%;border-radius:var(--pill);background:var(--warn);transition:width .25s linear}
#clock.low b{font-size:22px}#clock.low u{background:var(--err)}#clock.next u{background:var(--acc)}
.ready{font-size:34px;font-weight:700;color:var(--text);margin:26px 0 6px}
.list .k{width:100%;margin-top:10px;min-height:64px}
.k:disabled{opacity:.4}
.k.mine{outline:3px solid var(--warn)}.k.true{background:var(--ok);color:var(--bg)}.k.pick{background:var(--acc);color:var(--onAcc)}
#mapBox{position:relative;overflow:auto;max-height:62vh;border-radius:var(--r);background:var(--panel);touch-action:pan-x pan-y}
#mapIn{position:relative}#mapIn img{display:block;width:100%}
.pin{position:absolute;width:22px;height:22px;margin:-11px 0 0 -11px;border-radius:var(--r);border:3px solid var(--bg);pointer-events:none}
#pad{width:100%;aspect-ratio:1;background:#fff;border-radius:var(--r);touch-action:none;display:block}
.pens{display:flex;gap:8px;margin-top:8px}.pens button{flex:1;height:40px;border-radius:var(--r);border:3px solid transparent}
.pens button.sel{border-color:var(--warn)}
.letters{display:grid;grid-template-columns:repeat(6,1fr);gap:6px;margin-top:10px}.letters .k{min-height:52px;font-size:22px}
.tiles{font:700 30px monospace;letter-spacing:6px;text-align:center;margin:10px 0}
#remote{max-width:380px;margin:0 auto}
.modes{display:flex;background:var(--surface);border-radius:var(--pill);padding:4px;gap:4px;margin-bottom:18px}
.modes button{flex:1;border:0;background:none;color:var(--muted);font:600 15px system-ui,sans-serif;padding:10px 0;border-radius:var(--pill)}
.modes button.sel{background:var(--warn);color:var(--onWarn)}
.mode{min-height:300px;display:flex;flex-direction:column;align-items:center;justify-content:center}.mode.hide{display:none}
.ring{position:relative;width:min(78vw,300px);aspect-ratio:1;border-radius:var(--round);background:var(--surface);box-shadow:0 10px 30px #0004;border:1px solid var(--line)}
.rk{position:absolute;border:0;background:none;width:34%;height:34%;border-radius:var(--round);color:var(--text)}
.rk i{display:block;width:0;height:0;margin:auto;border:11px solid transparent}
.rk.aU{top:2%;left:33%}.rk.aU i{border-bottom:14px solid currentColor;border-top:0}
.rk.aD{bottom:2%;left:33%}.rk.aD i{border-top:14px solid currentColor;border-bottom:0}
.rk.aL{left:2%;top:33%}.rk.aL i{border-right:14px solid currentColor;border-left:0}
.rk.aR{right:2%;top:33%}.rk.aR i{border-left:14px solid currentColor;border-right:0}
.rk.down,.rk:active{color:var(--warn)}
.rok{position:absolute;left:31%;top:31%;width:38%;height:38%;border-radius:var(--round);border:0;background:var(--acc);color:var(--onAcc);font:700 22px system-ui,sans-serif;box-shadow:0 4px 14px #0007}
.rok.down{background:var(--warn);color:var(--onWarn)}
.dock{display:flex;align-items:center;gap:10px;margin-top:22px}
.ico{flex:1;border:0;background:var(--surface);color:var(--text);border-radius:var(--r);padding:10px 0 8px;display:flex;flex-direction:column;align-items:center;gap:2px}
.ico b{font-size:24px;line-height:1}.ico span{font-size:12px;color:var(--muted)}
.ico.down{background:var(--warn);color:var(--onWarn)}.ico.down span{color:var(--bg)}
.rocker{display:flex;align-items:center;background:var(--surface);border-radius:var(--r);overflow:hidden}
.rocker button{border:0;background:none;color:var(--text);font-size:28px;width:44px;height:58px;line-height:1}
.rocker span{font-size:12px;color:var(--muted)}.rocker button.down{background:var(--warn);color:var(--onWarn)}
#touch{width:100%;background:var(--panel);border:1px solid var(--line);border-radius:var(--r);touch-action:none;display:block;box-shadow:inset 0 0 0 1px #ffffff08}
.hint{font-size:14px;text-align:center}#lost{margin:8px 14px;padding:10px;border-radius:var(--r);background:var(--warn);color:var(--bg)}
#mText input{font-size:24px;text-align:center;border-radius:var(--r)}
.duo{display:flex;gap:10px;width:100%;margin-top:12px}
.pill{flex:1;min-height:52px;border:0;border-radius:var(--pill);background:var(--panel);color:var(--text);font:600 17px system-ui,sans-serif}
.pill.acc{background:var(--acc);color:var(--onAcc)}.pill:active{background:var(--warn);color:var(--onWarn)}
.num{display:grid;grid-template-columns:repeat(3,1fr);gap:12px;width:100%}
.num button{aspect-ratio:1.5;border:0;border-radius:var(--r);background:var(--surface);color:var(--text);font:600 28px system-ui,sans-serif}
.num button:active{background:var(--warn);color:var(--onWarn)}.num .acc{background:var(--acc);color:var(--onAcc)}
body{padding-bottom:var(--under,0px)}
#under{position:fixed;left:0;right:0;bottom:0;z-index:2;background:var(--surface);border-top:1px solid var(--line);padding:0 14px env(safe-area-inset-bottom)}
#underBar{display:flex;align-items:center;justify-content:space-between;max-width:420px;margin:0 auto;gap:8px;width:100%;height:44px;border:0;background:none;color:var(--text);font:600 16px system-ui,sans-serif}
#underKeys{display:grid;grid-template-columns:1fr 1.2fr 1fr 14px 1.5fr;grid-template-rows:58px 58px;gap:8px;max-width:420px;margin:0 auto;padding-bottom:12px;touch-action:none}
#underKeys.hide{display:none}#underKeys .k{min-height:0;font-size:20px}#underKeys i{display:block;width:0;height:0;margin:auto;border:10px solid transparent}
.uL{grid-area:1/1/3/2}.uU{grid-area:1/2}.uD{grid-area:2/2}.uR{grid-area:1/3/3/4}.uO{grid-area:1/5}.uB{grid-area:2/5}
.uL i{border-right:13px solid currentColor!important;border-left:0!important}.uR i{border-left:13px solid currentColor!important;border-right:0!important}
.uU i{border-bottom:13px solid currentColor!important;border-top:0!important}.uD i{border-top:13px solid currentColor!important;border-bottom:0!important}
#underKeys .uO.down{background:var(--warn);color:var(--onWarn)}
@media(max-height:480px){#underKeys{grid-template-rows:44px 44px;gap:6px;padding-bottom:8px}#underBar{height:36px}}
#note{position:fixed;z-index:3;left:12px;right:12px;bottom:calc(16px + var(--under,0px));padding:14px;border-radius:var(--r);background:var(--warn);color:var(--onWarn);text-align:center;font-weight:700}
#ask{margin:8px 14px;padding:12px;border-radius:var(--r);background:var(--surface);border:2px solid var(--acc)}#ask p,#lost p{color:inherit}#lost b{display:block}
.lead{display:flex;gap:10px;margin-top:14px}.lead .k{flex:1;min-height:52px;font-size:16px}
#msg{font-size:22px;color:var(--text);text-align:center;min-height:30px}
#full{color:var(--text);text-align:center}.small{font-size:14px}
ol{padding-left:22px}
</style></head><body>
<header><i id="mark" role="img" aria-label="Braino!"></i><span id="dot"></span><span id="me"></span></header>
<p id="lost" class="hint hide" data-t="LOST">Lost the console. If it is joining a Wi-Fi network, join this phone to that network too and scan the new code on the TV.</p>
<div id="ask" class="hide"></div>
<nav><button id="tabR" class="sel" data-t="Remote">Remote</button><button id="tabP" data-t="Group games">Group games</button></nav>
<main>
<section id="remote">
 <div id="pairBox" class="mode hide"><h2 data-t="Type the code on the TV">Type the code on the TV</h2>
  <p class="hint" data-t="PAIR_HELP">The TV shows a four-digit code on its phone card and in About. Type it here and this phone becomes the remote.</p>
  <input id="pairIn" inputmode="numeric" pattern="[0-9]*" maxlength="4" autocomplete="off">
  <div class="duo"><button class="pill" id="pairShow" data-t="Show the code on the TV">Show the code on the TV</button><button class="pill acc" id="pairGo" data-t="Use as remote">Use as remote</button></div>
  <p id="pairMsg" class="hint"></p></div>
 <div id="rCtl">
 <p id="pinWait" class="hint hide"></p>
 <div class="modes" id="modes"><button data-m="pad" class="sel" data-t="Remote">Remote</button><button data-m="touch" data-t="Touch">Touch</button><button data-m="text" data-t="Keys">Keys</button><button data-m="digits">123</button></div>
 <div id="mPad" class="mode">
  <div class="ring">
   <button class="rk aU" data-k="up" aria-label="Up" data-ta="Up"><i></i></button><button class="rk aR" data-k="right" aria-label="Right" data-ta="Right"><i></i></button>
   <button class="rk aD" data-k="down" aria-label="Down" data-ta="Down"><i></i></button><button class="rk aL" data-k="left" aria-label="Left" data-ta="Left"><i></i></button>
   <button class="rok" data-k="ok" data-t="OK">OK</button>
  </div>
 </div>
 <div id="mTouch" class="mode hide"><canvas id="touch"></canvas><p class="hint" data-t="Drag a finger: it is a finger on the TV">Drag a finger: it is a finger on the TV</p></div>
 <div id="mText" class="mode hide"><p class="hint" data-t="Type with your phone's keyboard">Type with your phone's keyboard</p>
  <input id="typed" autocomplete="off" autocapitalize="none" autocorrect="off" spellcheck="false" enterkeyhint="done">
  <div class="duo"><button class="pill" id="tDel">&#9003; <span data-t="Delete">Delete</span></button><button class="pill acc" id="tOk" data-t="Done">Done</button></div></div>
 <div id="mDigits" class="mode hide"><div class="num" id="num"></div></div>
 <div class="dock">
  <button class="ico" data-k="back" aria-label="Back" data-ta="Back"><b>&#8617;</b><span data-t="Back">Back</span></button>
  <button class="ico" data-k="home" aria-label="Home" data-ta="Home"><b>&#8962;</b><span data-t="Home">Home</span></button>
  <button class="ico" data-k="tab" aria-label="Next tab" data-ta="Next tab"><b>&#8677;</b><span data-t="Tab">Tab</span></button>
  <div class="rocker"><button data-k="prev" aria-label="Previous page" data-ta="Previous page">&#8249;</button><span data-t="Page">Page</span><button data-k="next" aria-label="Next page" data-ta="Next page">&#8250;</button></div>
 </div>
 </div>
</section>
<section id="party" class="hide">
 <div id="join"><p data-t="Your name">Your name</p><input id="name" maxlength="12" autocomplete="off">
  <button class="k wide" id="go" data-t="Join">Join</button><p id="full" class="hide"></p></div>
 <div id="play" class="hide">
  <div id="msg"></div>
  <button class="big hide" id="buzz" data-t="BUZZ">BUZZ</button>
  <div class="ans hide" id="ans"><button class="k" data-a="0">A</button><button class="k" data-a="1">B</button><button class="k" data-a="2">C</button><button class="k" data-a="3">D</button></div>
  <ol id="order"></ol>
 </div>
 <div id="stage" class="hide"></div>
 <div id="party0">
 <button class="k wide" id="games" data-t="Group games">Group games</button>
 <button class="k wide" id="toggle">Start group games</button>
 <button class="k wide" id="show" data-t="Show join code on TV">Show join code on TV</button>
 <p data-t="GROUP_HELP">Group games: Pin drop, Draw and guess, Bluff quiz, Spelling bee, Number race, Which is more?, Name one and Quiz time. Or open a quiz on the TV: when the answers are up, the first to buzz answers.</p>
 </div>
</section>
<div id="under" class="hide">
 <button id="underBar" aria-expanded="false"><span data-t="Remote">Remote</span><b id="underSign">&#9650;</b></button>
 <div id="underKeys" class="hide">
  <button class="k uL" data-k="left" aria-label="Left" data-ta="Left"><i></i></button><button class="k uU" data-k="up" aria-label="Up" data-ta="Up"><i></i></button>
  <button class="k uD" data-k="down" aria-label="Down" data-ta="Down"><i></i></button><button class="k uR" data-k="right" aria-label="Right" data-ta="Right"><i></i></button>
  <button class="k ok uO" data-k="ok" data-t="OK">OK</button><button class="k uB" data-k="back" data-t="Back">Back</button>
 </div>
</div>
<div id="note" class="hide"></div>
</main>
<script>
"use strict";
const T={"es":{"LOST":"Se perdió la consola. Si se está uniendo a una red wifi, une también este teléfono a esa red y escanea el nuevo código de la tele.","Remote":"Mando","Touch":"Táctil","Keys":"Teclas","Drag a finger: it is a finger on the TV":"Desliza un dedo: es un dedo en la tele","Type with your phone's keyboard":"Escribe con el teclado del teléfono","Delete":"Borrar","Done":"Listo","Back":"Atrás","Home":"Inicio","Tab":"Pestaña","Page":"Página","Your name":"Tu nombre","Join":"Unirse","BUZZ":"¡YA!","Show join code on TV":"Mostrar el código en la tele","GROUP_HELP":"Juegos en grupo: Marca en el mapa, Dibuja y adivina, Quiz del farol, Concurso de deletreo, Carrera de números, ¿Cuál es más?, Di uno y Hora del quiz. O abre un quiz en la tele: cuando salgan las respuestas, responde quien pulse primero.","A fake answer":"Una respuesta falsa","Buzz to answer":"Pulsa para responder","Buzzed!":"¡Pulsado!","Clear":"Borrar","End game":"Terminar partida","End group games":"Terminar juegos en grupo","End":"Terminar","Game over":"Fin de la partida","Group games":"Juegos en grupo","Guess":"Adivinar","Hear the word":"Oír la palabra","Lock in my pin":"Fijar mi marca","Next":"Siguiente","No pin this round.":"Sin marca esta ronda.","No voice on this phone: look quickly!":"Este teléfono no tiene voz: ¡mira rápido!","Other game":"Otro juego","Pinned. Waiting for the others.":"Marcado. Esperando a los demás.","Play again":"Jugar otra vez","Send my fake":"Enviar mi falsa","Sent. Waiting for the others.":"Enviado. Esperando a los demás.","Spot on!":"¡Exacto!","Start group games":"Empezar juegos en grupo","Start":"Empezar","Tap the map where you think it is, then lock it in.":"Toca el mapa donde crees que está y fíjalo.","The first player":"El primer jugador","The group is full.":"El grupo está lleno.","Voted. Waiting for the others.":"Votado. Esperando a los demás.","Waiting for a question":"Esperando una pregunta","Which is the real answer?":"¿Cuál es la respuesta real?","World map":"Mapa del mundo","You got it! Watch the others.":"¡Acertaste! Mira a los demás.","Your answer":"Tu respuesta","Your guess":"Tu intento","Your turn: the next letter.":"Te toca: la siguiente letra.","Zoom in":"Acercar","Zoom out":"Alejar","Look at the TV.":"Mira la tele.","Be quick: one try.":"Rápido: un solo intento.","Right!":"¡Correcto!","Right! Waiting for the others.":"¡Correcto! Esperando a los demás.","Not this one. Waiting for the others.":"Esta no. Esperando a los demás.","OK":"OK","Up":"Arriba","Down":"Abajo","Left":"Izquierda","Right":"Derecha","Next tab":"Pestaña siguiente","Previous page":"Página anterior","Next page":"Página siguiente","{name} is answering":"{name} está respondiendo","{name} answered":"{name} respondió","{name}  +{seconds} s":"{name}  +{seconds} s","{name} is choosing a game.":"{name} está eligiendo un juego.","{name} is choosing the quiz.":"{name} está eligiendo el quiz.","{name} starts the game.":"{name} empieza el juego.","You scored {points}. The scores are on the TV.":"Has sumado {points}. Los puntos están en la tele.","{n} s left":"Quedan {n} s","{km} km away.":"A {km} km.","It was: {word}":"Era: {word}","{name} is drawing. {n} letters.":"{name} está dibujando. {n} letras.","Draw: {word}. No letters or numbers!":"Dibuja: {word}. ¡Sin letras ni números!","{answer}  (yours)":"{answer}  (tuya)","+{n} this round":"+{n} esta ronda","You are a Bee.":"Eres una abeja.","You are a Wasp.":"Eres una avispa.","You are a spectator.":"Estás mirando.","Bees are spelling.":"Deletrean las abejas.","Wasps are spelling.":"Deletrean las avispas.","Spelt! The word was {word}.":"¡Bien deletreado! La palabra era {word}.","Not this time. The word was {word}.":"Esta vez no. La palabra era {word}.","{name} types the next letter.":"{name} escribe la siguiente letra.","The answer was {answer}.":"La respuesta era {answer}.","{n} in a row":"{n} seguidas","Not this time.":"Esta vez no.","Picked. Waiting for the others.":"Elegido. Esperando a los demás.","{n} in a row so far.":"{n} seguidas por ahora.","Tap the one that is more.":"Toca el que sea más.","{n} more to find.":"Faltan {n} por encontrar.","Send":"Enviar","All found. Waiting for the others.":"Todo encontrado. Esperando a los demás.","You scored +{n} this round.":"Has sumado +{n} esta ronda.","Also on the list: {list}":"También en la lista: {list}","Type the code on the TV":"Escribe el código de la tele","PAIR_HELP":"La tele muestra un código de cuatro cifras en su tarjeta para teléfonos y en Acerca de. Escríbelo aquí y este teléfono será el mando.","Show the code on the TV":"Mostrar el código en la tele","Use as remote":"Usar como mando","Wait, then try again.":"Espera y vuelve a intentarlo.","That is not the code on the TV.":"Ese no es el código de la tele.","The code is four digits.":"El código tiene cuatro cifras.","Three wrong codes: try again in {n} s":"Tres códigos incorrectos: inténtalo en {n} s","Three wrong PINs: try again in {n} s":"Tres PIN incorrectos: inténtalo en {n} s"},"fr":{"LOST":"Console perdue. Si elle rejoint un réseau Wi-Fi, connectez aussi ce téléphone à ce réseau et scannez le nouveau code sur la télé.","Remote":"Télécommande","Touch":"Tactile","Keys":"Clavier","Drag a finger: it is a finger on the TV":"Glissez un doigt : c'est un doigt sur la télé","Type with your phone's keyboard":"Tapez avec le clavier du téléphone","Delete":"Effacer","Done":"Terminé","Back":"Retour","Home":"Accueil","Tab":"Onglet","Page":"Page","Your name":"Votre nom","Join":"Rejoindre","BUZZ":"BUZZ","Show join code on TV":"Afficher le code sur la télé","GROUP_HELP":"Jeux en groupe : Épingle sur la carte, Dessin à deviner, Quiz du bluff, Concours d'orthographe, Course aux nombres, Lequel est plus ?, Nommez-en un et L'heure du quiz. Ou ouvrez un quiz sur la télé : quand les réponses s'affichent, le premier à buzzer répond.","A fake answer":"Une fausse réponse","Buzz to answer":"Buzzez pour répondre","Buzzed!":"Buzzé !","Clear":"Effacer","End game":"Fin de partie","End group games":"Arrêter les jeux en groupe","End":"Arrêter","Game over":"Partie terminée","Group games":"Jeux en groupe","Guess":"Deviner","Hear the word":"Écouter le mot","Lock in my pin":"Valider mon épingle","Next":"Suivant","No pin this round.":"Pas d'épingle cette manche.","No voice on this phone: look quickly!":"Pas de voix sur ce téléphone : regardez vite !","Other game":"Autre jeu","Pinned. Waiting for the others.":"Épinglé. On attend les autres.","Play again":"Rejouer","Send my fake":"Envoyer ma fausse réponse","Sent. Waiting for the others.":"Envoyé. On attend les autres.","Spot on!":"En plein dans le mille !","Start group games":"Lancer les jeux en groupe","Start":"Commencer","Tap the map where you think it is, then lock it in.":"Touchez la carte là où vous pensez que c'est, puis validez.","The first player":"Le premier joueur","The group is full.":"Le groupe est complet.","Voted. Waiting for the others.":"Voté. On attend les autres.","Waiting for a question":"En attente d'une question","Which is the real answer?":"Quelle est la vraie réponse ?","World map":"Carte du monde","You got it! Watch the others.":"Trouvé ! Regardez les autres.","Your answer":"Votre réponse","Your guess":"Votre proposition","Your turn: the next letter.":"À vous : la lettre suivante.","Zoom in":"Zoomer","Zoom out":"Dézoomer","Look at the TV.":"Regardez la télé.","Be quick: one try.":"Vite : un seul essai.","Right!":"Juste !","Right! Waiting for the others.":"Juste ! On attend les autres.","Not this one. Waiting for the others.":"Pas celle-ci. On attend les autres.","OK":"OK","Up":"Haut","Down":"Bas","Left":"Gauche","Right":"Droite","Next tab":"Onglet suivant","Previous page":"Page précédente","Next page":"Page suivante","{name} is answering":"{name} répond","{name} answered":"{name} a répondu","{name}  +{seconds} s":"{name}  +{seconds} s","{name} is choosing a game.":"{name} choisit un jeu.","{name} is choosing the quiz.":"{name} choisit le quiz.","{name} starts the game.":"{name} lance la partie.","You scored {points}. The scores are on the TV.":"Vous marquez {points}. Les scores sont sur la télé.","{n} s left":"Encore {n} s","{km} km away.":"À {km} km.","It was: {word}":"C'était : {word}","{name} is drawing. {n} letters.":"{name} dessine. {n} lettres.","Draw: {word}. No letters or numbers!":"Dessinez : {word}. Ni lettres ni chiffres !","{answer}  (yours)":"{answer}  (la vôtre)","+{n} this round":"+{n} cette manche","You are a Bee.":"Vous êtes une abeille.","You are a Wasp.":"Vous êtes une guêpe.","You are a spectator.":"Vous regardez.","Bees are spelling.":"Les abeilles épellent.","Wasps are spelling.":"Les guêpes épellent.","Spelt! The word was {word}.":"Bien épelé ! Le mot était {word}.","Not this time. The word was {word}.":"Pas cette fois. Le mot était {word}.","{name} types the next letter.":"{name} tape la lettre suivante.","The answer was {answer}.":"La réponse était {answer}.","{n} in a row":"{n} d'affilée","Not this time.":"Pas cette fois.","Picked. Waiting for the others.":"Choisi. On attend les autres.","{n} in a row so far.":"{n} d'affilée pour l'instant.","Tap the one that is more.":"Touchez celui qui a le plus.","{n} more to find.":"Encore {n} à trouver.","Send":"Envoyer","All found. Waiting for the others.":"Tout trouvé. On attend les autres.","You scored +{n} this round.":"Vous marquez +{n} cette manche.","Also on the list: {list}":"Aussi dans la liste : {list}","Type the code on the TV":"Tapez le code affiché sur la télé","PAIR_HELP":"La télé affiche un code à quatre chiffres sur sa carte pour téléphones et dans À propos. Tapez-le ici et ce téléphone devient la télécommande.","Show the code on the TV":"Afficher le code sur la télé","Use as remote":"Utiliser comme télécommande","Wait, then try again.":"Patientez, puis réessayez.","That is not the code on the TV.":"Ce n'est pas le code de la télé.","The code is four digits.":"Le code a quatre chiffres.","Three wrong codes: try again in {n} s":"Trois codes faux : réessayez dans {n} s","Three wrong PINs: try again in {n} s":"Trois PIN faux : réessayez dans {n} s"},"hi":{"LOST":"कंसोल से संपर्क टूट गया। अगर वह किसी वाई-फ़ाई नेटवर्क से जुड़ रहा है, तो इस फ़ोन को भी उसी नेटवर्क से जोड़ें और टीवी पर नया कोड स्कैन करें।","Remote":"रिमोट","Touch":"टच","Keys":"कीबोर्ड","Drag a finger: it is a finger on the TV":"उंगली घुमाइए: यह टीवी पर उंगली है","Type with your phone's keyboard":"फ़ोन के कीबोर्ड से लिखिए","Delete":"मिटाएँ","Done":"हो गया","Back":"पीछे","Home":"होम","Tab":"टैब","Page":"पेज","Your name":"आपका नाम","Join":"जुड़ें","BUZZ":"बज़","Show join code on TV":"टीवी पर जुड़ने का कोड दिखाएँ","GROUP_HELP":"समूह खेल: नक्शे पर निशान, चित्र बनाओ और पहचानो, झांसा क्विज़, वर्तनी प्रतियोगिता, संख्या दौड़, कौन ज़्यादा?, एक नाम बताओ और क्विज़ का समय। या टीवी पर कोई क्विज़ खोलें: जवाब आने पर, जो पहले बज़ करे वही जवाब देगा।","A fake answer":"एक नकली जवाब","Buzz to answer":"जवाब देने के लिए बज़ करें","Buzzed!":"बज़ हो गया!","Clear":"साफ़ करें","End game":"खेल ख़त्म करें","End group games":"समूह खेल ख़त्म करें","End":"ख़त्म करें","Game over":"खेल ख़त्म","Group games":"समूह खेल","Guess":"अनुमान","Hear the word":"शब्द सुनें","Lock in my pin":"मेरा निशान पक्का करें","Next":"आगे","No pin this round.":"इस दौर में कोई निशान नहीं।","No voice on this phone: look quickly!":"इस फ़ोन में आवाज़ नहीं: जल्दी देखें!","Other game":"दूसरा खेल","Pinned. Waiting for the others.":"निशान लग गया। बाकी का इंतज़ार।","Play again":"फिर से खेलें","Send my fake":"मेरा नकली जवाब भेजें","Sent. Waiting for the others.":"भेज दिया। बाकी का इंतज़ार।","Spot on!":"बिल्कुल सही!","Start group games":"समूह खेल शुरू करें","Start":"शुरू करें","Tap the map where you think it is, then lock it in.":"नक्शे पर वहाँ छुएँ जहाँ आपको लगता है, फिर पक्का करें।","The first player":"पहला खिलाड़ी","The group is full.":"समूह भर गया है।","Voted. Waiting for the others.":"वोट हो गया। बाकी का इंतज़ार।","Waiting for a question":"सवाल का इंतज़ार","Which is the real answer?":"असली जवाब कौन सा है?","World map":"दुनिया का नक्शा","You got it! Watch the others.":"आपने पहचान लिया! बाकी को देखें।","Your answer":"आपका जवाब","Your guess":"आपका अनुमान","Your turn: the next letter.":"आपकी बारी: अगला अक्षर।","Zoom in":"बड़ा करें","Zoom out":"छोटा करें","Look at the TV.":"टीवी देखें।","Be quick: one try.":"जल्दी करें: एक ही मौका।","Right!":"सही!","Right! Waiting for the others.":"सही! बाकी का इंतज़ार।","Not this one. Waiting for the others.":"यह नहीं। बाकी का इंतज़ार।","OK":"ठीक है","Up":"ऊपर","Down":"नीचे","Left":"बाएँ","Right":"दाएँ","Next tab":"अगला टैब","Previous page":"पिछला पेज","Next page":"अगला पेज","{name} is answering":"{name} जवाब दे रहे हैं","{name} answered":"{name} ने जवाब दिया","{name}  +{seconds} s":"{name}  +{seconds} सेकंड","{name} is choosing a game.":"{name} खेल चुन रहे हैं।","{name} is choosing the quiz.":"{name} क्विज़ चुन रहे हैं।","{name} starts the game.":"{name} खेल शुरू करेंगे।","You scored {points}. The scores are on the TV.":"आपको {points} अंक मिले। अंक टीवी पर हैं।","{n} s left":"{n} सेकंड बाकी","{km} km away.":"{km} किमी दूर।","It was: {word}":"यह था: {word}","{name} is drawing. {n} letters.":"{name} चित्र बना रहे हैं। {n} अक्षर।","Draw: {word}. No letters or numbers!":"बनाइए: {word}। कोई अक्षर या अंक नहीं!","{answer}  (yours)":"{answer}  (आपका)","+{n} this round":"इस दौर में +{n}","You are a Bee.":"आप मधुमक्खी हैं।","You are a Wasp.":"आप ततैया हैं।","You are a spectator.":"आप दर्शक हैं।","Bees are spelling.":"मधुमक्खियाँ वर्तनी बता रही हैं।","Wasps are spelling.":"ततैये वर्तनी बता रहे हैं।","Spelt! The word was {word}.":"सही वर्तनी! शब्द था {word}।","Not this time. The word was {word}.":"इस बार नहीं। शब्द था {word}।","{name} types the next letter.":"{name} अगला अक्षर लिखेंगे।","The answer was {answer}.":"जवाब था {answer}।","{n} in a row":"लगातार {n}","Not this time.":"इस बार नहीं।","Picked. Waiting for the others.":"चुन लिया। बाकी का इंतज़ार।","{n} in a row so far.":"अब तक लगातार {n}।","Tap the one that is more.":"जो ज़्यादा है उसे छुएँ।","{n} more to find.":"{n} और ढूँढने हैं।","Send":"भेजें","All found. Waiting for the others.":"सब मिल गए। बाकी का इंतज़ार।","You scored +{n} this round.":"इस दौर में आपको +{n} मिले।","Also on the list: {list}":"सूची में ये भी थे: {list}","Type the code on the TV":"टीवी पर दिखा कोड लिखें","PAIR_HELP":"टीवी अपने फ़ोन वाले कार्ड पर और परिचय में चार अंकों का कोड दिखाता है। उसे यहाँ लिखें, तो यह फ़ोन रिमोट बन जाएगा।","Show the code on the TV":"टीवी पर कोड दिखाएँ","Use as remote":"रिमोट की तरह इस्तेमाल करें","Wait, then try again.":"रुकें, फिर कोशिश करें।","That is not the code on the TV.":"यह टीवी वाला कोड नहीं है।","The code is four digits.":"कोड चार अंकों का है।","Three wrong codes: try again in {n} s":"तीन गलत कोड: {n} सेकंड बाद फिर कोशिश करें","Three wrong PINs: try again in {n} s":"तीन गलत पिन: {n} सेकंड बाद फिर कोशिश करें"},"ru":{"LOST":"Связь с консолью потеряна. Если она подключается к сети Wi-Fi, подключите этот телефон к той же сети и отсканируйте новый код на телевизоре.","Remote":"Пульт","Touch":"Сенсор","Keys":"Клавиатура","Drag a finger: it is a finger on the TV":"Ведите пальцем: это палец на экране телевизора","Type with your phone's keyboard":"Пишите с клавиатуры телефона","Delete":"Стереть","Done":"Готово","Back":"Назад","Home":"Домой","Tab":"Вкладка","Page":"Страница","Your name":"Ваше имя","Join":"Войти","BUZZ":"ЖМИ","Show join code on TV":"Показать код на телевизоре","GROUP_HELP":"Групповые игры: «Метка на карте», «Рисуй и угадывай», «Викторина-блеф», «Конкурс правописания», «Числовая гонка», «Чего больше?», «Назови одно» и «Время викторины». Или откройте викторину на телевизоре: когда появятся ответы, отвечает тот, кто нажмёт первым.","A fake answer":"Ложный ответ","Buzz to answer":"Жмите, чтобы ответить","Buzzed!":"Нажато!","Clear":"Очистить","End game":"Закончить игру","End group games":"Закончить групповые игры","End":"Закончить","Game over":"Игра окончена","Group games":"Групповые игры","Guess":"Угадать","Hear the word":"Послушать слово","Lock in my pin":"Закрепить метку","Next":"Дальше","No pin this round.":"В этом раунде без метки.","No voice on this phone: look quickly!":"На этом телефоне нет голоса: смотрите быстрее!","Other game":"Другая игра","Pinned. Waiting for the others.":"Метка стоит. Ждём остальных.","Play again":"Ещё раз","Send my fake":"Отправить ложный","Sent. Waiting for the others.":"Отправлено. Ждём остальных.","Spot on!":"В точку!","Start group games":"Начать групповые игры","Start":"Начать","Tap the map where you think it is, then lock it in.":"Коснитесь карты там, где, по-вашему, это место, и закрепите.","The first player":"Первый игрок","The group is full.":"Группа заполнена.","Voted. Waiting for the others.":"Голос принят. Ждём остальных.","Waiting for a question":"Ждём вопрос","Which is the real answer?":"Какой ответ настоящий?","World map":"Карта мира","You got it! Watch the others.":"Угадали! Смотрите на остальных.","Your answer":"Ваш ответ","Your guess":"Ваша догадка","Your turn: the next letter.":"Ваш ход: следующая буква.","Zoom in":"Приблизить","Zoom out":"Отдалить","Look at the TV.":"Смотрите на телевизор.","Be quick: one try.":"Быстрее: одна попытка.","Right!":"Верно!","Right! Waiting for the others.":"Верно! Ждём остальных.","Not this one. Waiting for the others.":"Не этот. Ждём остальных.","OK":"ОК","Up":"Вверх","Down":"Вниз","Left":"Влево","Right":"Вправо","Next tab":"Следующая вкладка","Previous page":"Предыдущая страница","Next page":"Следующая страница","{name} is answering":"{name} отвечает","{name} answered":"{name} ответил(а)","{name}  +{seconds} s":"{name}  +{seconds} с","{name} is choosing a game.":"{name} выбирает игру.","{name} is choosing the quiz.":"{name} выбирает викторину.","{name} starts the game.":"Игру начнёт {name}.","You scored {points}. The scores are on the TV.":"Ваши очки: {points}. Все очки — на телевизоре.","{n} s left":"Осталось {n} с","{km} km away.":"Промах на {km} км.","It was: {word}":"Это было: {word}","{name} is drawing. {n} letters.":"{name} рисует. Букв: {n}.","Draw: {word}. No letters or numbers!":"Нарисуйте: {word}. Без букв и цифр!","{answer}  (yours)":"{answer}  (ваш)","+{n} this round":"+{n} за раунд","You are a Bee.":"Вы — пчела.","You are a Wasp.":"Вы — оса.","You are a spectator.":"Вы смотрите.","Bees are spelling.":"Пишут пчёлы.","Wasps are spelling.":"Пишут осы.","Spelt! The word was {word}.":"Верно! Слово было: {word}.","Not this time. The word was {word}.":"Не в этот раз. Слово было: {word}.","{name} types the next letter.":"Следующую букву вводит {name}.","The answer was {answer}.":"Ответ был: {answer}.","{n} in a row":"{n} подряд","Not this time.":"Не в этот раз.","Picked. Waiting for the others.":"Выбрано. Ждём остальных.","{n} in a row so far.":"Пока {n} подряд.","Tap the one that is more.":"Коснитесь того, чего больше.","{n} more to find.":"Осталось найти: {n}.","Send":"Отправить","All found. Waiting for the others.":"Всё найдено. Ждём остальных.","You scored +{n} this round.":"За раунд: +{n}.","Also on the list: {list}":"Ещё в списке: {list}","Type the code on the TV":"Введите код с телевизора","PAIR_HELP":"Телевизор показывает четырёхзначный код на карточке для телефонов и в разделе «О Braino». Введите его здесь, и этот телефон станет пультом.","Show the code on the TV":"Показать код на телевизоре","Use as remote":"Сделать пультом","Wait, then try again.":"Подождите и попробуйте снова.","That is not the code on the TV.":"Это не тот код, что на телевизоре.","The code is four digits.":"В коде четыре цифры.","Three wrong codes: try again in {n} s":"Три неверных кода: попробуйте через {n} с","Three wrong PINs: try again in {n} s":"Три неверных PIN: попробуйте через {n} с"},"pt":{"LOST":"O console se perdeu. Se ele estiver entrando em um Wi-Fi, conecte este celular ao mesmo Wi-Fi e leia o novo código da TV.","Remote":"Controle","Touch":"Toque","Keys":"Teclas","Drag a finger: it is a finger on the TV":"Arraste um dedo: é um dedo na TV","Type with your phone's keyboard":"Escreva com o teclado do celular","Delete":"Apagar","Done":"Pronto","Back":"Voltar","Home":"Início","Tab":"Aba","Page":"Página","Your name":"Seu nome","Join":"Entrar","BUZZ":"JÁ!","Show join code on TV":"Mostrar o código na TV","GROUP_HELP":"Jogos em grupo: Alfinete no mapa, Desenhe e adivinhe, Quiz do blefe, Soletrando, Corrida de números, Qual é mais?, Diga um e Hora do quiz. Ou abra um quiz na TV: quando as respostas aparecerem, responde quem apertar primeiro.","A fake answer":"Uma resposta falsa","Buzz to answer":"Aperte para responder","Buzzed!":"Apertou!","Clear":"Limpar","End game":"Encerrar jogo","End group games":"Encerrar jogos em grupo","End":"Encerrar","Game over":"Fim de jogo","Group games":"Jogos em grupo","Guess":"Palpite","Hear the word":"Ouvir a palavra","Lock in my pin":"Fixar meu alfinete","Next":"Próximo","No pin this round.":"Sem alfinete nesta rodada.","No voice on this phone: look quickly!":"Este celular não tem voz: olhe rápido!","Other game":"Outro jogo","Pinned. Waiting for the others.":"Fixado. Esperando os outros.","Play again":"Jogar de novo","Send my fake":"Enviar minha falsa","Sent. Waiting for the others.":"Enviado. Esperando os outros.","Spot on!":"Na mosca!","Start group games":"Começar jogos em grupo","Start":"Começar","Tap the map where you think it is, then lock it in.":"Toque no mapa onde você acha que é e fixe.","The first player":"O primeiro jogador","The group is full.":"O grupo está cheio.","Voted. Waiting for the others.":"Votado. Esperando os outros.","Waiting for a question":"Esperando uma pergunta","Which is the real answer?":"Qual é a resposta verdadeira?","World map":"Mapa do mundo","You got it! Watch the others.":"Acertou! Veja os outros.","Your answer":"Sua resposta","Your guess":"Seu palpite","Your turn: the next letter.":"Sua vez: a próxima letra.","Zoom in":"Aproximar","Zoom out":"Afastar","Look at the TV.":"Olhe para a TV.","Be quick: one try.":"Rápido: uma chance só.","Right!":"Certo!","Right! Waiting for the others.":"Certo! Esperando os outros.","Not this one. Waiting for the others.":"Não é esta. Esperando os outros.","OK":"OK","Up":"Para cima","Down":"Para baixo","Left":"Esquerda","Right":"Direita","Next tab":"Próxima aba","Previous page":"Página anterior","Next page":"Próxima página","{name} is answering":"{name} está respondendo","{name} answered":"{name} respondeu","{name}  +{seconds} s":"{name}  +{seconds} s","{name} is choosing a game.":"{name} está escolhendo um jogo.","{name} is choosing the quiz.":"{name} está escolhendo o quiz.","{name} starts the game.":"{name} começa o jogo.","You scored {points}. The scores are on the TV.":"Você fez {points}. Os pontos estão na TV.","{n} s left":"Faltam {n} s","{km} km away.":"A {km} km.","It was: {word}":"Era: {word}","{name} is drawing. {n} letters.":"{name} está desenhando. {n} letras.","Draw: {word}. No letters or numbers!":"Desenhe: {word}. Sem letras nem números!","{answer}  (yours)":"{answer}  (sua)","+{n} this round":"+{n} nesta rodada","You are a Bee.":"Você é uma Abelha.","You are a Wasp.":"Você é uma Vespa.","You are a spectator.":"Você está assistindo.","Bees are spelling.":"As Abelhas soletram.","Wasps are spelling.":"As Vespas soletram.","Spelt! The word was {word}.":"Soletrou certo! A palavra era {word}.","Not this time. The word was {word}.":"Desta vez não. A palavra era {word}.","{name} types the next letter.":"{name} escreve a próxima letra.","The answer was {answer}.":"A resposta era {answer}.","{n} in a row":"{n} seguidos","Not this time.":"Desta vez não.","Picked. Waiting for the others.":"Escolhido. Esperando os outros.","{n} in a row so far.":"{n} seguidos até agora.","Tap the one that is more.":"Toque no que é mais.","{n} more to find.":"Faltam {n} para achar.","Send":"Enviar","All found. Waiting for the others.":"Achou tudo. Esperando os outros.","You scored +{n} this round.":"Você fez +{n} nesta rodada.","Also on the list: {list}":"Também na lista: {list}","Type the code on the TV":"Digite o código da TV","PAIR_HELP":"A TV mostra um código de quatro números no cartão para celulares e em Sobre. Digite-o aqui, e este celular vira o controle.","Show the code on the TV":"Mostrar o código na TV","Use as remote":"Usar como controle","Wait, then try again.":"Espere e tente de novo.","That is not the code on the TV.":"Esse não é o código da TV.","The code is four digits.":"O código tem quatro números.","Three wrong codes: try again in {n} s":"Três códigos errados: tente de novo em {n} s","Three wrong PINs: try again in {n} s":"Três PINs errados: tente de novo em {n} s"}};
let lang="en";
/* What the page says itself; a key that is not the English is in EN. Text from
 * the console arrives in its language and is shown as it comes, never through t(). */
const EN={"PAIR_HELP":"The TV shows a four-digit code on its phone card and in About. Type it here and this phone becomes the remote.","LOST":"Lost the console. If it is joining a Wi-Fi network, join this phone to that network too and scan the new code on the TV.","GROUP_HELP":"Group games: Pin drop, Draw and guess, Bluff quiz, Spelling bee, Number race, Which is more?, Name one and Quiz time. Or open a quiz on the TV: when the answers are up, the first to buzz answers."};
function t(s){const d=T[lang];return d&&d[s]!==undefined?d[s]:EN[s]!==undefined?EN[s]:s}
/* A whole sentence with {name}-style places, so a translator sees the sentence. */
function tf(s,v){return t(s).replace(/\{(\w+)\}/g,(m,k)=>v[k]!==undefined?String(v[k]):m)}
function lum(h){const n=parseInt(h.slice(1),16),c=[n>>16,n>>8&255,n&255].map(v=>{v/=255;return v<=.03928?v/12.92:Math.pow((v+.055)/1.055,2.4)});return .2126*c[0]+.7152*c[1]+.0722*c[2]}
/* The console's theme and language: the phone wears what the TV wears. */
let lookWas="";
function applyLook(k){if(!k)return;const sig=JSON.stringify(k);if(sig===lookWas)return;lookWas=sig;const r=document.documentElement.style;
 [["bg","bg"],["surface","surface"],["panel","panel"],["bar","bar"],["barText","barText"],["text","text"],["muted","muted"],["outline","line"],
  ["accent","acc"],["onAccent","onAcc"],["success","ok"],["error","err"],["warning","warn"],["onWarning","onWarn"]].forEach(([a,b])=>{if(k[a])r.setProperty("--"+b,k[a])});
 const sq=!k.radius;r.setProperty("--r",sq?"0px":Math.min(24,k.radius*3)+"px");r.setProperty("--pill",sq?"0px":"999px");r.setProperty("--round",sq?"0%":"50%");
 const dark=lum(k.bg||"#000000")<.2;r.setProperty("color-scheme",dark?"dark":"light");
 const m=document.querySelector('meta[name=theme-color]');if(m)m.content=k.bar||k.bg;
 if(k.lang&&k.lang!==lang){lang=k.lang;document.documentElement.lang=lang;document.querySelectorAll("[data-t]").forEach(e=>e.textContent=t(e.dataset.t));
  document.querySelectorAll("[data-ta]").forEach(e=>e.setAttribute("aria-label",t(e.dataset.ta)))}}
let lostAt=0,ws=null,token=localStorage.getItem("brainoToken")||"0",st={party:false},joined=false;
/* The key this phone was given when it last typed the TV's code: 64 random
 * bits, worth nothing once the console restarts or the code is changed. */
let pairKey=localStorage.getItem("brainoKey")||"0",paired=false,pairUntil=0,pinUntil=0;
const $=id=>document.getElementById(id);
function send(s){if(ws&&ws.readyState===1)ws.send(s)}
/* A phone that slept may have been closed by the console without hearing of
 * it, and would sit on a dead line: back in view and told nothing for 15 s,
 * the page asks for a new one. The seat comes with the token. */
let heard=0;
/* What to do as the console changes networks (issue 413). It came just before
 * the connection goes and stays when it has gone: until this page has a new
 * one, or the console is heard long after, so that it never went. */
let movingAt=0;
function moving(m){movingAt=Date.now();const L=$("lost");L.textContent="";L.appendChild(el("b","",m.title));
 m.steps.forEach((s,k)=>L.appendChild(el("p","",(k+1)+". "+s)));L.classList.remove("hide");window.scrollTo(0,0)}
function movedOver(){movingAt=0;$("lost").textContent=t("LOST");$("lost").classList.add("hide")}
let askWas="";
function ask(a){const A=$("ask"),k=JSON.stringify(a||0);A.classList.toggle("hide",!a);if(k===askWas)return;askWas=k;A.textContent="";if(!a)return;
 A.appendChild(el("h2","",a.title));A.appendChild(el("p","",a.text));const r=el("div","lead");
 r.appendChild(btn(a.no,"say no"));r.appendChild(btn(a.yes,"say yes","ok"));A.appendChild(r);window.scrollTo(0,0)}
document.addEventListener("visibilitychange",()=>{if(document.hidden||!ws||ws.readyState!==1||Date.now()-heard<15000)return;
 const old=ws;old.onclose=old.onmessage=null;connect();old.close()});
function connect(){
 ws=new WebSocket("ws://"+location.host+"/ws");heard=Date.now();
 ws.onopen=()=>{$("dot").className="on";clearTimeout(lostAt);lostAt=0;movedOver();send("hello "+token+" "+pairKey)};
 ws.onclose=()=>{$("dot").className="";if(!lostAt)lostAt=setTimeout(()=>$("lost").classList.remove("hide"),3000);setTimeout(connect,1000)};
 ws.onmessage=e=>{heard=Date.now();let m;try{m=JSON.parse(e.data)}catch(x){return}
  if(m.t==="you"){token=String(m.token);localStorage.setItem("brainoToken",token);joined=m.seat>=0;$("me").textContent=m.name||"";
   if(m.remote===false){document.querySelector("nav").classList.add("hide");tab(true)}
   paired=!!m.paired}
  if(m.t==="paired"){pairKey=String(m.key);localStorage.setItem("brainoKey",pairKey);paired=true;$("pairIn").value="";$("pairMsg").textContent=""}
  if(m.t==="pair"){$("pairIn").value="";$("pairMsg").textContent=m.r==="wait"?t("Wait, then try again."):t("That is not the code on the TV.")}
  if(m.t==="note"){note(m.text);return}
  if(m.t==="moving"){moving(m);return}
  if(m.t==="state"){st=m;if(movingAt&&Date.now()-movingAt>20000)movedOver();applyLook(m.look);if(m.paired!==undefined)paired=!!m.paired;
   pairUntil=m.pairWait?Date.now()+m.pairWait*1000:0;pinUntil=m.pinWait?Date.now()+m.pinWait*1000:0}
  draw()};
}
function tab(p){letGo();$("remote").classList.toggle("hide",p);$("party").classList.toggle("hide",!p);$("tabR").classList.toggle("sel",!p);$("tabP").classList.toggle("sel",p);under()}
$("tabR").onclick=()=>tab(false);$("tabP").onclick=()=>tab(true);
document.querySelectorAll("[data-k]").forEach(b=>{const k=b.dataset.k;
 const dn=e=>{e.preventDefault();b.classList.add("down");send("key "+k+" 1");if(navigator.vibrate)navigator.vibrate(15)};
 const up=e=>{e.preventDefault();if(!b.classList.contains("down"))return;b.classList.remove("down");send("key "+k+" 0")};
 b.addEventListener("pointerdown",dn);b.addEventListener("pointerup",up);b.addEventListener("pointercancel",up);b.addEventListener("pointerleave",up)});
/* Whatever key is held, let go: its page, or the question it was pressed
 * over, has gone from under the finger. */
function letGo(){document.querySelectorAll("[data-k]").forEach(b=>{if(b.classList.contains("down")){b.classList.remove("down");send("key "+b.dataset.k+" 0")}})}
/* The small remote under a group game, so nobody goes to the other tab for
 * an arrow. It stands at the foot of the window and the page ends above it,
 * so it covers nothing and nothing moves as a question changes. Where the
 * phone is needed whole (drawing, the map, the letters, the keyboard) it is
 * one line, and a tap opens it for that moment only; elsewhere the player's
 * last choice holds, and with none it is open where there is room. Whether
 * there is, a question says: the page before the first one is short, and a
 * remote open there folded under the thumb as the question came. */
const UNDER_TALL=190;
let underWant=localStorage.getItem("brainoUnder"),underNow=null,underTight=false,underFor="",underRoom=true,underSeen=false,typing=false;
function under(){const sg=st.stage||{mode:"off"},on=paired&&joined&&!$("party").classList.contains("hide")&&(sg.mode!=="off"||!!st.party);
 const tight=typing||sg.phase==="draw"||sg.phase==="aim"||sg.phase==="spell";
 if(tight!==underTight){underTight=tight;underNow=null}
 /* Room is asked of each screen, and one without any settles it for the game. */
 const what=sg.mode+"|"+(sg.game||"")+"|"+window.innerHeight;if(what!==underFor){underFor=what;underRoom=true;underSeen=false}
 if(sg.phase!=="ready")underSeen=true;
 const P=$("party");if(P.offsetTop+P.offsetHeight+UNDER_TALL>window.innerHeight)underRoom=false;
 const open=on&&(underNow!==null?underNow:tight?false:underWant?underWant==="open":underRoom&&underSeen);
 if(!open&&!$("underKeys").classList.contains("hide"))letGo();
 $("under").classList.toggle("hide",!on);$("underKeys").classList.toggle("hide",!open);
 $("underSign").textContent=open?"\u25bc":"\u25b2";$("underBar").setAttribute("aria-expanded",String(open));
 document.documentElement.style.setProperty("--under",(on?$("under").offsetHeight:0)+"px")}
$("underBar").onclick=()=>{const open=$("underKeys").classList.contains("hide");
 if(underTight)underNow=open;else{underWant=open?"open":"shut";localStorage.setItem("brainoUnder",underWant)}under()};
$("stage").addEventListener("focusin",e=>{if(e.target&&e.target.tagName==="INPUT"){typing=true;under()}});
$("stage").addEventListener("focusout",()=>{typing=false;under()});
window.addEventListener("resize",()=>under());
const ty=$("typed");let tyLast="",modeNow="pad",modeAuto="pad";
function setMode(m){modeNow=m;[["pad","mPad"],["touch","mTouch"],["text","mText"],["digits","mDigits"]].forEach(([k,id])=>$(id).classList.toggle("hide",k!==m));
 document.querySelectorAll("#modes button").forEach(b=>b.classList.toggle("sel",b.dataset.m===m));
 if(m==="touch")sizeTouch();
 if(m==="text"){ty.value="";tyLast="";if(!$("remote").classList.contains("hide"))ty.focus()}else ty.blur()}
document.querySelectorAll("#modes button").forEach(b=>b.onclick=()=>setMode(b.dataset.m));
ty.addEventListener("input",()=>{const v=ty.value;let i=0;while(i<v.length&&i<tyLast.length&&v[i]===tyLast[i])i++;
 for(let d=tyLast.length-i;d>0;d--)send("del");const add=v.slice(i);if(add)send("text "+add);tyLast=v});
ty.addEventListener("keydown",e=>{if(e.key==="Enter"){e.preventDefault();send("enter");ty.value="";tyLast=""}
 else if(e.key==="Backspace"&&ty.value===""){e.preventDefault();send("del")}});
$("tDel").onclick=()=>{send("del");ty.value=ty.value.slice(0,-1);tyLast=ty.value};
$("tOk").onclick=()=>{send("enter");ty.value="";tyLast=""};
["1","2","3","4","5","6","7","8","9","del","0","ok"].forEach(k=>{const b=el("button",k==="ok"?"acc":"",k==="del"?"\u232b":k==="ok"?"OK":k);
 if(k==="ok")b.dataset.t="OK";else if(k==="del"){b.setAttribute("aria-label","Delete");b.dataset.ta="Delete"}
 b.onclick=()=>{send(k==="del"?"del":k==="ok"?"enter":"text "+k);if(navigator.vibrate)navigator.vibrate(10)};$("num").appendChild(b)});
const tc=$("touch"),tx=tc.getContext("2d");let tLast=0,tOn=false,tPrev=null;
function sizeTouch(){const r=(st.sw&&st.sh)?st.sh/st.sw:9/16;tc.width=tc.clientWidth;tc.height=Math.round(tc.clientWidth*r)}
function tpos(e){const r=tc.getBoundingClientRect();return[Math.max(0,Math.min(1,(e.clientX-r.left)/r.width)),Math.max(0,Math.min(1,(e.clientY-r.top)/r.height))]}
function tsend(p){send("t d "+Math.round(p[0]*1000)+" "+Math.round(p[1]*1000))}
tc.addEventListener("pointerdown",e=>{e.preventDefault();tc.setPointerCapture(e.pointerId);tOn=true;const p=tpos(e);tPrev=p;tsend(p);tLast=Date.now()});
tc.addEventListener("pointermove",e=>{if(!tOn)return;e.preventDefault();const p=tpos(e);
 tPrev=p;
 const now=Date.now();if(now-tLast>=30){tsend(p);tLast=now}});
const tup=e=>{if(!tOn)return;tOn=false;if(tPrev)tsend(tPrev);send("t u")};
tc.addEventListener("pointerup",tup);tc.addEventListener("pointercancel",tup);
$("go").onclick=()=>{const n=$("name").value.trim();if(n)send("name "+n)};
$("toggle").onclick=()=>send("party "+(st.party?"0":"1"));
$("show").onclick=()=>send("show");
$("pairShow").onclick=()=>send("show");
function pairSend(){const v=$("pairIn").value.replace(/\D/g,"");if(v.length===4)send("pair "+v);else $("pairMsg").textContent=t("The code is four digits.")}
$("pairGo").onclick=pairSend;
$("pairIn").addEventListener("keydown",e=>{if(e.key==="Enter"){e.preventDefault();pairSend()}});
/* The two waits count down here, from the seconds each state said. */
let pairWaited=false;
function waits(){const now=Date.now(),pw=Math.ceil((pairUntil-now)/1000),nw=Math.ceil((pinUntil-now)/1000);
 $("pairGo").disabled=pw>0;if(pw>0)$("pairMsg").textContent=tf("Three wrong codes: try again in {n} s",{n:pw});
 else if(pairWaited)$("pairMsg").textContent="";pairWaited=pw>0;
 $("pinWait").classList.toggle("hide",!(nw>0&&modeNow==="digits"));if(nw>0)$("pinWait").textContent=tf("Three wrong PINs: try again in {n} s",{n:nw})}
setInterval(waits,500);
$("games").onclick=()=>send("pick list");
$("buzz").onclick=()=>{send("buzz");if(navigator.vibrate)navigator.vibrate(40)};
document.querySelectorAll("[data-a]").forEach(b=>b.onclick=()=>send("answer "+b.dataset.a));
function draw(){
 /* The console says what its screen wants; the page follows it whenever
  * that changes, and a choice made by hand holds until it changes again. */
 const want=st.mode||"pad";if(want!==modeAuto){modeAuto=want;setMode(want)}
 /* Until this phone has typed the TV's code, the Remote tab asks for it. */
 $("pairBox").classList.toggle("hide",paired);$("rCtl").classList.toggle("hide",!paired);waits();
 ask(paired?st.ask:null);
 $("toggle").textContent=st.party?t("End group games"):t("Start group games");
 $("join").classList.toggle("hide",joined);$("play").classList.toggle("hide",!joined||!st.party);
 /* Every state says whether there is a seat, so a phone turned away is told
  * until one comes free, and can then join with the form above. */
 const full=!joined&&!!st.full;
 $("full").textContent=full?t("The group is full."):"";$("full").classList.toggle("hide",!full);
 const ph=st.phase||"wait";
 $("buzz").classList.toggle("hide",!(ph==="buzz"&&!st.buzzed));
 $("ans").classList.toggle("hide",!(ph==="answering"&&st.mine));
 let m=t("Waiting for a question");
 if(ph==="buzz")m=st.buzzed?t("Buzzed!"):t("Buzz to answer");
 if(ph==="answering")m=st.mine?t("Your answer"):tf("{name} is answering",{name:st.winner});
 if(ph==="answered")m=tf("{name} answered",{name:st.winner});
 $("msg").textContent=st.party?m:"";
 const sg=st.stage||{mode:"off"},up=sg.mode!=="off";$("msg").classList.toggle("hide",up);
 $("stage").classList.toggle("hide",!up||!joined);$("party0").classList.toggle("hide",up&&joined);
 if(up){$("buzz").classList.add("hide");$("ans").classList.add("hide");$("msg").textContent="";$("order").textContent=""}
 if(up&&joined)stage(sg);
 const ol=$("order");ol.textContent="";
 (st.order||[]).forEach(o=>{const li=document.createElement("li");li.textContent=o[1]?tf("{name}  +{seconds} s",{name:o[0],seconds:(o[1]/1000).toFixed(2)}):o[0];ol.appendChild(li)});
 under();
}
let noteT=0;function note(text){const n=$("note");n.textContent=text;n.classList.remove("hide");clearTimeout(noteT);noteT=setTimeout(()=>n.classList.add("hide"),2200)}
function el(tag,cls,text){const e=document.createElement(tag);if(cls)e.className=cls;if(text!==undefined)e.textContent=text;return e}
function btn(text,msg,cls){const b=el("button","k "+(cls||""),text);b.onclick=()=>{send(msg);if(navigator.vibrate)navigator.vibrate(15)};return b}
let shownKey="",pin=null,pen=0,said="";
function stage(sg){
 const S=$("stage"),key=[sg.mode,sg.game,sg.phase,sg.ready||"",sg.prompt||sg.q||sg.word||"",sg.n||0,sg.done,sg.placed,sg.got,sg.myTurn,sg.typed,sg.leader,(sg.answers||[]).length,sg.ask||"",lang].join("|");
 if(sg.sec!==undefined)tick(sg);
 if(sg.mode==="play"&&sg.game==="names")namesPatch(sg);
 if(key===shownKey)return;shownKey=key;letGo();typing=false;
 if(!(sg.mode==="play"&&sg.game==="draw"&&sg.phase==="draw")){drawing=null;ink=[]}
 S.textContent="";
 const lead=sg.leader,who=sg.leaderName||t("The first player");
 if(sg.mode==="pick"){S.appendChild(el("h2","",t("Group games")));
  if(!lead){S.appendChild(el("p","",tf("{name} is choosing a game.",{name:who})));return}
  const L=el("div","list");sg.games.forEach(g=>L.appendChild(btn(g[1],"pick "+g[0])));S.appendChild(L);S.appendChild(btn(t("End"),"end","wide"));return}
 /* The title, the how-to, the question and its choices are the console's,
  * already in its language: shown as they come. */
 if(sg.mode==="lobby"&&sg.ask){S.appendChild(el("h2","",sg.title));S.appendChild(el("p","",sg.ask));
  if(!lead){S.appendChild(el("p","",tf("{name} is choosing the quiz.",{name:who})));return}
  const L=el("div","list");sg.choices.forEach((c,k)=>L.appendChild(btn(c,"choose "+k)));S.appendChild(L);S.appendChild(btn(t("Back"),"choose back","wide"));return}
 if(sg.mode==="lobby"){S.appendChild(el("h2","",sg.title));S.appendChild(el("p","",sg.how));if(sg.english)S.appendChild(el("p","small",sg.english));
  if(lead){S.appendChild(btn(t("Start"),"start","wide pick"));S.appendChild(btn(t("Other game"),"pick list","wide"))}
  else S.appendChild(el("p","",tf("{name} starts the game.",{name:who})));return}
 if(sg.mode==="scores"){S.appendChild(el("h2","",t("Game over")));S.appendChild(el("p","",tf("You scored {points}. The scores are on the TV.",{points:sg.points})));
  if(lead){S.appendChild(btn(t("Play again"),"start","wide pick"));S.appendChild(btn(t("Other game"),"pick list","wide"));S.appendChild(btn(t("End"),"end","wide"))}return}
 S.appendChild(el("h2","",sg.title));const clock=el("div");clock.id="clock";clock.appendChild(el("b"));
 const bar=el("i");bar.appendChild(el("u"));clock.appendChild(bar);S.appendChild(clock);clockShow();
 /* The moment before a question: which one it is, and nothing to press. */
 if(sg.phase==="ready"){S.appendChild(el("p","ready",sg.ready));if(sg.more)S.appendChild(el("p","",sg.more))}
 else ({map:mapUi,draw:drawUi,bluff:bluffUi,spell:spellUi,race:raceUi,more:moreUi,names:namesUi,quiz:quizUi})[sg.game](S,sg);
 if(lead){const r=el("div","lead");const n=btn(t("Next"),"next");n.disabled=sg.phase==="ready";r.appendChild(n);r.appendChild(btn(t("End game"),"end"));S.appendChild(r)}
}
/* The television's clock: how many milliseconds this part had left as the
 * console said so, and how long it is. After the answer, "next" is what it
 * runs to, with %d for the seconds; before a question it stands still, full. */
let clockEnd=0,clockSg={};function tick(sg){clockSg=sg;clockEnd=Date.now()+(sg.left===undefined?sg.sec*1000:sg.left)}
function clockShow(){const c=$("clock");if(!c)return;const sg=clockSg,still=sg.phase==="ready";
 if(sg.len===0){c.className="";c.children[0].textContent="";c.children[1].children[0].style.width="0%";return}
 const left=still?sg.left:Math.max(0,clockEnd-Date.now()),n=Math.ceil(left/1000),len=sg.len||sg.sec*1000||1;
 c.className=still?"":sg.next?"next":n<=5?"low":"";
 c.children[0].textContent=still?sg.get||"":!n?"":sg.next?sg.next.replace("%d",n):tf("{n} s left",{n:n});
 c.children[1].children[0].style.width=Math.min(100,100*left/len)+"%"}
setInterval(clockShow,250);
function mapUi(S,sg){S.appendChild(el("p","",sg.prompt));
 const box=el("div");box.id="mapBox";const inn=el("div");inn.id="mapIn";const img=el("img");img.src="/map.svg";img.alt=t("World map");inn.appendChild(img);box.appendChild(inn);S.appendChild(box);
 const z=el("div","lead");let zoom=1;[[t("Zoom in"),2],[t("Zoom out"),.5]].forEach(a=>{const b=el("button","k",a[0]);b.onclick=()=>{zoom=Math.min(6,Math.max(1,zoom*a[1]));inn.style.width=(zoom*100)+"%"};z.appendChild(b)});S.appendChild(z);
 const put=(lon,lat,c)=>{const d=el("div","pin");d.style.left=((lon+180)/360*100)+"%";d.style.top=((84-lat)/142*100)+"%";d.style.background=c;inn.appendChild(d);return d};
 if(sg.phase==="aim"&&!sg.placed){let mark=null;
  img.onclick=e=>{const r=img.getBoundingClientRect();const lon=(e.clientX-r.left)/r.width*360-180,lat=84-(e.clientY-r.top)/r.height*142;pin=[lon,lat];if(mark)mark.remove();mark=put(lon,lat,"#f5b82e");go.disabled=false};
  const go=el("button","k wide pick",t("Lock in my pin"));go.disabled=true;go.onclick=()=>{if(pin)send("g pin "+pin[0].toFixed(2)+" "+pin[1].toFixed(2))};S.appendChild(go);
  S.appendChild(el("p","",t("Tap the map where you think it is, then lock it in.")));return}
 if(sg.phase==="aim"){if(pin)put(pin[0],pin[1],"#f5b82e");S.appendChild(el("p","",t("Pinned. Waiting for the others.")));return}
 if(pin&&sg.km>=0)put(pin[0],pin[1],"#f5b82e");put(sg.lon,sg.lat,"#3cc46a");
 S.appendChild(el("p","",sg.result!=null?sg.result:sg.km<0?t("No pin this round."):(sg.km<10?t("Spot on!"):tf("{km} km away.",{km:sg.km}))+"  +"+sg.got));pin=null}
/* The drawing is kept as its strokes, [pen, x, y, x, y, ...] in thousandths of
 * the pad, and painted from them: whole again after every stroke, when the
 * pad changes size and when the page comes back, so nothing a browser does to
 * the picture stays. Painted with filled shapes on a canvas the browser keeps
 * in memory: one phone filled the whole pad for a line with round ends. */
let drawing=null,ink=[];
function padFit(){if(drawing)drawing.fit()}
window.addEventListener("resize",padFit);document.addEventListener("visibilitychange",padFit);
function drawUi(S,sg){
 if(sg.phase==="reveal"){S.appendChild(el("p","",tf("It was: {word}",{word:sg.word})));return}
 if(sg.phase==="guess"){S.appendChild(el("p","",sg.line!=null?sg.line:tf("{name} is drawing. {n} letters.",{name:sg.drawer,n:sg.letters})));
  if(sg.got){S.appendChild(el("p","",t("You got it! Watch the others.")));return}
  const i=el("input");i.maxLength=40;i.autocomplete="off";i.placeholder=t("Your guess");S.appendChild(i);
  const g=el("button","k wide pick",t("Guess"));g.onclick=()=>{const v=i.value.trim();if(v){send("g guess "+v);i.value="";i.focus()}};S.appendChild(g);
  i.onkeydown=e=>{if(e.key==="Enter")g.onclick()};return}
 S.appendChild(el("p","",tf("Draw: {word}. No letters or numbers!",{word:sg.word})));
 const c=el("canvas");c.id="pad";S.appendChild(c);const P=el("div","pens");
 (sg.pens||[]).forEach((col,k)=>{const b=el("button",k===pen?"sel":"");b.style.background=col;b.onclick=()=>{pen=k;P.querySelectorAll("button").forEach((x,j)=>x.className=j===k?"sel":"")};P.appendChild(b)});S.appendChild(P);
 const cl=el("button","k wide",t("Clear"));cl.onclick=()=>{send("g clear");cur=null;buf=[];ink=[];paint()};S.appendChild(cl);
 const ctx=c.getContext("2d",{willReadFrequently:true}),pens=sg.pens||["#000"];
 /* cur is the stroke being drawn and hand the finger drawing it: another
  * finger draws nothing. But one that has hardly moved (far) may be the
  * thumb holding the phone, so nothing of it is sent before it lifts, and
  * the next finger takes its place, its dot gone. */
 let cur=null,hand=null,buf=[],first=0,far=false;
 const flush=all=>{if(!buf.length||!cur||!(far||all))return;send("g d "+first+" "+cur[0]+" "+buf.join(" "));buf=[];first=0};
 setTimeout(function loop(){if(drawing!==c)return;flush();setTimeout(loop,60)},60);
 const at=e=>{const b=c.getBoundingClientRect(),m=v=>Math.max(0,Math.min(1000,Math.round(v*1000)));return[m((e.clientX-b.left)/b.width),m((e.clientY-b.top)/b.height)]};
 const sc=v=>v*c.width/1000,wid=k=>c.width*(pens[k].toLowerCase()==="#ffffff"?.04:.012);
 function dot(k,x,y){ctx.fillStyle=pens[k];ctx.beginPath();ctx.arc(sc(x),sc(y),wid(k)/2,0,Math.PI*2);ctx.closePath();ctx.fill()}
 function line(k,x,y,u,v){const l=Math.hypot(u-x,v-y);if(l){const w=wid(k)/2/l,a=(y-v)*w,b=(u-x)*w;
   ctx.fillStyle=pens[k];ctx.beginPath();ctx.moveTo(sc(x)+a,sc(y)+b);ctx.lineTo(sc(u)+a,sc(v)+b);ctx.lineTo(sc(u)-a,sc(v)-b);ctx.lineTo(sc(x)-a,sc(y)-b);ctx.closePath();ctx.fill()}
  dot(k,u,v)}
 function paint(){ctx.fillStyle="#ffffff";ctx.fillRect(0,0,c.width,c.height);
  ink.forEach(q=>{dot(q[0],q[1],q[2]);for(let j=3;j<q.length;j+=2)line(q[0],q[j-2],q[j-1],q[j],q[j+1])})}
 /* As many pixels as the phone has; none while the other tab is up. */
 c.fit=()=>{const n=Math.round(c.clientWidth*Math.min(3,window.devicePixelRatio||1));if(!n)return;if(c.width!==n||c.height!==n)c.width=c.height=n;paint()};
 drawing=c;requestAnimationFrame(c.fit);
 const lift=e=>{if(e&&e.pointerId!==hand)return;flush(1);cur=null;hand=null;c.fit()};
 c.onpointerdown=e=>{if(cur&&!e.isPrimary){if(far)return;ink.pop();cur=null;buf=[];paint()}flush(1);e.preventDefault();hand=e.pointerId;far=false;try{c.setPointerCapture(hand)}catch(x){}
  if(c.width<2||Math.abs(c.width-c.clientWidth*Math.min(3,window.devicePixelRatio||1))>1)c.fit();
  const p=at(e);cur=[pen<pens.length?pen:0,p[0],p[1]];ink.push(cur);first=1;buf=[p[0],p[1]];dot(cur[0],p[0],p[1])};
 c.onpointermove=e=>{if(!cur||e.pointerId!==hand)return;const p=at(e),n=cur.length,x=cur[n-2],y=cur[n-1];if(Math.abs(p[0]-x)+Math.abs(p[1]-y)<6)return;
  line(cur[0],x,y,p[0],p[1]);cur.push(p[0],p[1]);if(Math.abs(p[0]-cur[1])+Math.abs(p[1]-cur[2])>=20)far=true;buf.push(p[0],p[1]);if(buf.length>=80)flush()};
 c.onpointerup=c.onpointercancel=c.onlostpointercapture=lift;
}
function bluffUi(S,sg){S.appendChild(el("p","",sg.q));
 if(sg.phase==="write"){if(sg.done){S.appendChild(el("p","",t("Sent. Waiting for the others.")));return}
  const i=el("input");i.maxLength=40;i.autocomplete="off";i.placeholder=t("A fake answer");S.appendChild(i);
  const b=el("button","k wide pick",t("Send my fake"));b.onclick=()=>{const v=i.value.trim();if(v)send("g fake "+v)};S.appendChild(b);return}
 const L=el("div","list");(sg.answers||[]).forEach((a,k)=>{const b=btn(a[1]==="1"||a[1]===1?tf("{answer}  (yours)",{answer:a[0]}):a[0],"g vote "+k,(a[2]?"mine ":"")+(a[3]?"true":""));
  if(sg.phase!=="vote"||sg.done||a[1])b.disabled=true;L.appendChild(b)});S.appendChild(L);
 if(sg.phase==="vote")S.appendChild(el("p","",sg.done?t("Voted. Waiting for the others."):t("Which is the real answer?")));
 else S.appendChild(el("p","",sg.result!=null?sg.result:tf("+{n} this round",{n:sg.got||0})))}
function speak(w,s){if(!window.speechSynthesis)return false;const v=speechSynthesis.getVoices().filter(v=>v.localService&&/^en/i.test(v.lang));if(!v.length)return false;
 speechSynthesis.cancel();const u=new SpeechSynthesisUtterance(w+". "+(s||"").replace("___",w)+". "+w+".");u.voice=v[0];u.rate=.85;speechSynthesis.speak(u);return true}
/* "line", "turn" and "result" are the console's words; "team" and "playing" are only names to compare. */
function spellUi(S,sg){
 S.appendChild(el("p","",sg.line!=null?sg.line:(sg.team==="Bees"?t("You are a Bee."):sg.team==="Wasps"?t("You are a Wasp."):t("You are a spectator."))+" "+(sg.playing==="Bees"?t("Bees are spelling."):t("Wasps are spelling."))));
 let tiles="";for(let k=0;k<sg.length;k++)tiles+=k<sg.typed.length?sg.typed[k].toUpperCase():"_";S.appendChild(el("div","tiles",tiles));
 if(sg.phase==="reveal"){S.appendChild(el("p","",sg.result!=null?sg.result:sg.spelt?tf("Spelt! The word was {word}.",{word:sg.say}):tf("Not this time. The word was {word}.",{word:sg.say})));return}
 if(sg.ours){const h=el("button","k wide",t("Hear the word"));const peek=()=>{if(!speak(sg.say,sg.sentence)){note(t("No voice on this phone: look quickly!"));h.textContent=sg.say;setTimeout(()=>h.textContent=t("Hear the word"),1500)}};h.onclick=peek;S.appendChild(h);
  if(said!==sg.n+sg.say&&sg.typed.length===0){said=sg.n+sg.say;speak(sg.say,sg.sentence)}}
 const turn=sg.turn!=null?sg.turn:sg.myTurn?t("Your turn: the next letter."):sg.ours?tf("{name} types the next letter.",{name:sg.speller}):"";
 if(turn)S.appendChild(el("p","",turn));
 if(sg.myTurn){const L=el("div","letters");"abcdefghijklmnopqrstuvwxyz".split("").forEach(ch=>L.appendChild(btn(ch.toUpperCase(),"g letter "+ch)));S.appendChild(L)}}
/* The number race, Which is more? and Name one. */
function raceUi(S,sg){S.appendChild(el("h2","",sg.q.replace("= ?","")));
 const A=el("div","ans");(sg.opts||[]).forEach((v,k)=>{const b=btn(String(v),"g opt "+k,(sg.choice===k?"mine ":"")+(sg.phase==="reveal"&&sg.answer===k?"true":""));
  if(sg.done||sg.phase!=="answer")b.disabled=true;A.appendChild(b)});S.appendChild(A);
 if(sg.phase==="reveal")S.appendChild(el("p","",sg.got?t("Right!")+"  +"+sg.got:tf("The answer was {answer}.",{answer:sg.opts[sg.answer]})));
 else if(sg.done)S.appendChild(el("p","",sg.right?t("Right! Waiting for the others."):t("Not this one. Waiting for the others.")));
 else S.appendChild(el("p","",t("Be quick: one try.")))}
/* The console's own quizzes: the picture stays on the TV, the answers come here. */
function quizUi(S,sg){if(sg.subject)S.appendChild(el("h2","",sg.subject));S.appendChild(el("p","",sg.q));if(sg.pic)S.appendChild(el("p","",t("Look at the TV.")));
 const L=el("div","list");(sg.opts||[]).forEach((v,k)=>{const b=btn(String.fromCharCode(65+k)+"   "+v,"g opt "+k,(sg.choice===k?"mine ":"")+(sg.phase==="reveal"&&sg.answer===k?"true":""));
  if(sg.done||sg.phase!=="answer")b.disabled=true;L.appendChild(b)});S.appendChild(L);
 if(sg.phase==="reveal")S.appendChild(el("p","",sg.got?t("Right!")+"  +"+sg.got:tf("The answer was {answer}.",{answer:sg.opts[sg.answer]})));
 else if(sg.done)S.appendChild(el("p","",sg.right?t("Right! Waiting for the others."):t("Not this one. Waiting for the others.")));
 else S.appendChild(el("p","",t("Be quick: one try.")))}
function moreUi(S,sg){S.appendChild(el("p","",sg.q));
 const L=el("div","list");(sg.sides||[]).forEach((v,k)=>{const b=btn(v+(sg.phase==="reveal"?"  ("+sg.amounts[k]+")":""),"g side "+k,(sg.choice===k?"mine ":"")+(sg.phase==="reveal"&&sg.answer===k?"true":""));
  if(sg.done||sg.phase!=="pick")b.disabled=true;L.appendChild(b)});S.appendChild(L);
 if(sg.phase==="reveal")S.appendChild(el("p","",sg.got?t("Right!")+"  +"+sg.got+(sg.run>1?"  ("+tf("{n} in a row",{n:sg.run})+")":""):t("Not this time.")));
 else S.appendChild(el("p","",sg.done?t("Picked. Waiting for the others."):(sg.run>0?tf("{n} in a row so far.",{n:sg.run}):t("Tap the one that is more."))))}
/* Name one's answers change in place: redrawing would take the focus from the box and close the phone's keyboard after every name. */
let namesL=null,namesLeft=null;
function namesPatch(sg){const f=sg.found||[];
 if(namesLeft&&namesLeft.isConnected)namesLeft.textContent=tf("{n} more to find.",{n:sg.each-f.length});
 if(namesL&&namesL.isConnected){namesL.textContent="";f.forEach(a=>namesL.appendChild(el("div","k chip",a[0]+(sg.phase==="reveal"?"  +"+a[1]:""))))}}
function namesUi(S,sg){S.appendChild(el("p","",sg.q));namesLeft=null;
 if(sg.phase==="name"&&!sg.done){const i=el("input");i.maxLength=40;i.autocomplete="off";i.placeholder=sg.letter.toUpperCase()+"...";S.appendChild(i);
  const g=el("button","k wide pick",t("Send"));g.onclick=()=>{const v=i.value.trim();if(v){send("g name "+v);i.value="";i.focus()}};S.appendChild(g);
  i.onkeydown=e=>{if(e.key==="Enter")g.onclick()};
  namesLeft=el("p","");S.appendChild(namesLeft)}
 else if(sg.phase==="name")S.appendChild(el("p","",t("All found. Waiting for the others.")));
 namesL=el("div","list");S.appendChild(namesL);namesPatch(sg);
 if(sg.phase==="reveal"){S.appendChild(el("p","",tf("You scored +{n} this round.",{n:sg.got||0})));
  if((sg.spares||[]).length)S.appendChild(el("p","",tf("Also on the list: {list}",{list:sg.spares.join(", ")})))}}
connect();
</script></body></html>
)PAGE";

}   // namespace HostPhoneServer
