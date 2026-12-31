# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Tests for host.py -- the every-console test, its player, and Play -- and
for what the page, the checks and the model are told of them:

    python tools/game_maker/test_host.py

Pure: no PC build is run and nothing waits. stand_in.py answers in the PC
build's place, and keeps the console's rule about who finds, is given and
opens a game from a card.
"""

import contextlib
import functools
import io
import json
import shutil
import sys
import tempfile
import threading
import time
import urllib.error
import urllib.request
from http.server import ThreadingHTTPServer
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import agent     # noqa: E402
import card      # noqa: E402
import checks    # noqa: E402
import cli       # noqa: E402
import drive     # noqa: E402
import host      # noqa: E402
import maker     # noqa: E402
import scaffold  # noqa: E402
import versions   # noqa: E402
import stand_in  # noqa: E402
from stand_in import FOUR, Game  # noqa: E402

GAME = "tapsquare"
RealConsole = host.Console


def quiet(_line):
    pass


@contextlib.contextmanager
def changed(thing, **names):
    real = {name: getattr(thing, name) for name in names}
    for name, value in names.items():
        setattr(thing, name, value)
    try:
        yield
    finally:
        for name, value in real.items():
            setattr(thing, name, value)


@contextlib.contextmanager
def the_maker(**how):
    """host.py with the stand-in for its PC build, made as `how` says, and one
    built game. Gives the consoles it starts, in order."""
    scratch = Path(tempfile.mkdtemp(prefix="gm-host-"))
    folder = scratch / "card" / GAME
    folder.mkdir(parents=True)
    (folder / "game.txt").write_text("id = %s\n" % GAME, encoding="utf-8")
    (folder / "game.wasm").write_bytes(b"\0asm the game")
    made = []

    def start(panel, log, data_dir, extra_env=None, window=False):
        made.append(stand_in.StandIn(panel, log, data_dir, extra_env, window, **how))
        return made[-1]

    with changed(host, Console=start, program=lambda: ["the stand-in"], time=stand_in.clock,
                 RUNS=scratch / "runs", SHOTS=scratch / "preview"), \
            changed(card, folder=lambda _gid: folder), changed(drive, Phone=stand_in.Phone):
        try:
            yield made
        finally:
            host.close_windows()
            stand_in.clock.consoles.clear()
            stand_in.StandIn.stored.clear()
            stand_in.StandIn.pages.clear()
            shutil.rmtree(scratch, ignore_errors=True)


def new_console():
    """A console as a run starts one: new, the game in its apps folder, its
    serial console open and its first-time setup still up."""
    con = host.Console("320x240", quiet, host._fresh("one", GAME))
    host._begin(con)
    return con


@functools.lru_cache(None)
def shape(how, needs=()):
    """The first shape held that way, on a panel quick to photograph."""
    return dict(next(s for s in host.shapes({"needs": list(needs)}) if s["how"] == how),
                size="320x240")


SHAPES = [shape("touch"), shape("pad"), shape("tv")]


def run(how, needs=(), **of_console):
    """One shape's run, and the console it ran on."""
    with the_maker(**of_console) as made:
        out = host.run_shape(GAME, shape(how, needs), quiet, needs_words=needs)
    return out, made[0]


def why_not(con, timeout=5):
    """What as_player() says when it cannot do it."""
    try:
        host.as_player(con, GAME, timeout)
    except host.Untried as e:
        return str(e)
    raise AssertionError("the game was given and its player chosen")


# ---- the player who is given the game ----------------------------------------

def test_the_game_is_given_before_its_player_is_chosen():
    with the_maker():
        con = new_console()
        assert host.as_player(con, GAME) == 1
        assert con.active == "1" and con.holds(GAME, "1")
        given, put_away = con.sent.index("game 1 %s on" % GAME), con.sent.index("set setup done")
        tapped = next(i for i, line in enumerate(con.sent) if line.startswith("@tap"))
        assert con.sent.index('profile-add "%s"' % host.PLAYER) < given < put_away < tapped, con.sent
        assert host._open(con, GAME) == "ok" and con.opened == (GAME, "1")


def test_a_player_chosen_first_is_given_nothing():
    """The order the maker kept until issue 74: the player added, the setup
    put away, the player chosen, and only then the game given. If this ever
    works, the stand-in is kinder than the console and the test above holds
    nothing."""
    with the_maker():
        con = new_console()
        con.command('profile-add "%s"' % host.PLAYER)
        con.command("set setup done")
        host._choose(con, 1, 30)
        for _ in range(5):
            con.host("open %s" % host.NO_GAME)
            assert con.command("game 1 %s on" % GAME) == "err range unknown game id"
        assert con.host("open %s" % GAME).endswith(" unknown") and con.opened is None


def test_nobody_opens_a_game_they_were_not_given():
    with the_maker():
        con = new_console()
        host.as_player(con, GAME)
        con.active = "guest"
        con.host("open %s" % GAME)
        assert con.opened is None and con.said("[apps] '%s' is a card game this player" % GAME)
        # What was approved is the file, not its name.
        con.active = "1"
        (con.data / "apps" / GAME / "game.wasm").write_bytes(b"\0asm another game")
        assert con.host("open %s" % GAME).endswith(" unknown") and con.opened is None


def test_why_the_game_could_not_be_given():
    with the_maker():
        con = new_console()
        con.command("set setup done")            # the administrator's session is over
        assert "did not find the game in its apps folder" in why_not(con)
    with the_maker(approves=False):
        assert "did not approve its file" in why_not(new_console())
    with the_maker(picker=False):
        assert "could not be chosen on the picker (it showed nothing)" in why_not(new_console())


# ---- what a run says of the game, and what it says of the test ---------------

def test_a_game_that_is_played():
    for how in ("touch", "keys", "pad", "tv"):
        out, con = run(how)
        assert out["result"] == "played" and not out["problems"] and not out["faults"], (how, out)
        assert con.opened == (GAME, "1"), con.opened          # its player, never Guest
        assert out["player"] == "%s (slot 1), given the game" % host.PLAYER
        assert [d["answered"] for d in out["drive"]] == [True], (how, out["drive"])
        assert len(out["shots"]) == 2 and out["area"] == "320x210"


def test_a_game_this_console_does_not_play():
    out, _con = run("pad", needs=("drawing",), dims=True)
    assert out["result"] == "dimmed" and not out["problems"] and not out["faults"], out
    # Where the console and the listing do not agree, the listing is wrong.
    out, _con = run("touch", dims=True)
    assert out["result"] == "failed" and "refused the game, though" in out["problems"][0], out
    out, _con = run("pad", needs=("drawing",))
    assert out["result"] == "failed" and "opened the game, though" in out["problems"][0], out


def test_a_fault_of_the_test_is_never_the_games():
    """Each of these used to come back as a problem with the game, and in the
    model's own loop went to the model to mend."""
    for of_console, words in (
            ({"card_games": False}, host.NO_CARD_GAMES),
            ({"approves": False}, "did not approve its file"),
            ({"picker": False}, "could not be chosen"),
            ({"refuses": True}, "refused the game to %s" % host.PLAYER)):
        out, _con = run("touch", **of_console)
        assert out["result"] == "untried" and out["problems"] == [], (of_console, out)
        assert len(out["faults"]) == 1 and words in out["faults"][0], (of_console, out["faults"])


def test_what_the_game_does_wrong_is_the_games():
    for game, words in (
            (Game(error="out of bounds memory access"), "could not start the game: error: out of"),
            (Game(boxes=(), flat=True), "The game drew nothing"),
            (Game(dies=True), "stopped while the game was open:\nERROR: AddressSanitizer")):
        out, _con = run("touch", game=game)
        assert out["result"] == "failed" and out["faults"] == [], out
        assert any(words in p for p in out["problems"]), (words, out["problems"])


def test_a_program_that_will_not_run_is_told_in_its_own_words():
    """The one part of host.Console the stand-in leaves out: a real program at
    the other end of its pipe, here a line of Python that ends at once."""
    def told(argv):
        with the_maker(), changed(host, Console=RealConsole, time=time, program=lambda: argv):
            out = host.run_shape(GAME, SHAPES[0], quiet)
        assert out["result"] == "untried" and out["problems"] == [], out
        return out["faults"][0]
    python = [sys.executable, "-c"]
    assert told(python + ["print('libSDL2 not found'); raise SystemExit(127)"]) == \
        "The PC build stopped by itself: libSDL2 not found"
    assert "ERROR: AddressSanitizer: SEGV" in told(python + ["print('ERROR: AddressSanitizer: SEGV')"])
    assert "could not be started" in told([str(HERE / "no-such-program")])


# ---- pressing it -------------------------------------------------------------

def test_a_press_that_changes_nothing_is_the_games():
    for how, by in (("touch", "taps on the screen"), ("pad", "the d-pad and A"),
                    ("tv", "a remote's arrows and OK")):
        out, _con = run(how, game=Game(answers=False))
        assert out["result"] == "failed" and len(out["problems"]) == 1, out
        assert out["problems"][0].startswith("Nothing pressed with %s changed the game." % by), out
        # Every control was pressed, and each press is on the record.
        assert [p["answered"] for p in out["drive"][0]["presses"]][:2] == [False, False], out
    for how in ("pad", "tv"):
        out, _con = run(how, game=Game(boxes=()))
        assert out["result"] == "failed" and len(out["problems"]) == 1, out
        assert "found nothing to stop on" in out["problems"][0], out


def test_an_answer_that_comes_late_is_an_answer():
    """Other tests run beside this one (tools/pc_tests.py), so a press can take
    seconds to show. Later than ANSWER_S is not an answer."""
    for how in ("touch", "pad", "tv"):
        out, _con = run(how, game=Game(late=3))
        assert out["result"] == "played" and not out["problems"], (how, out)
        assert out["drive"][0]["presses"][0]["answered"] is True, (how, out)


def test_a_game_that_needs_a_finger_owes_the_selector_nothing():
    """Trace on a console with keys beside its touch: its taps are what must be
    answered, and the listing is what keeps it off a console with keys alone."""
    for needs in (("drawing",), ("dragging",), ("quick-taps",)):
        for game in (Game(boxes=()), Game(answers=False)):
            out, _con = run("keys", needs=needs, game=game)
            assert out["result"] == "played" and not out["problems"], (needs, out)
    assert run("touch", needs=("drawing",), game=Game(answers=False))[0]["result"] == "failed"
    # Typing is no finger: a keyboard's keys are stops.
    assert run("keys", needs=("typing",), game=Game(answers=False))[0]["result"] == "failed"


def test_a_game_that_changes_by_itself_is_not_blamed_for_it():
    out, _con = run("pad", game=Game(answers=False, moves=True))
    assert out["result"] == "played" and out["drive"][0]["answered"] is None, out
    assert "cannot tell" in out["drive"][0]["line"], out


def test_ink_under_the_finger_is_an_answer():
    out, _con = run("tv", needs=("drawing",), game=Game(boxes=(), ink=True))
    assert out["result"] == "played" and not out["problems"], out
    assert {d["route"]: d["answered"] for d in out["drive"]} == {"remote": False, "phone-pad": True}


def test_a_phone_that_could_not_press_is_no_fault_of_the_game():
    for of_console, words in (
            ({"hooks": False}, host.NO_HOOKS),
            ({"pairs": False}, "did not take the test's phone"),
            ({"page": False}, "could not reach the console's page")):
        # As the remote and as the touch pad, and said once.
        out, _con = run("tv", needs=("drawing",), **of_console)
        assert out["result"] == "untried" and out["problems"] == [], (of_console, out)
        assert len(out["faults"]) == 1 and words in out["faults"][0], (of_console, out["faults"])
    # A phone whose console stopped under it says nothing: the console does.
    out, _con = run("tv", game=Game(dies=True))
    assert out["result"] == "failed" and out["faults"] == [], out
    assert "ERROR: AddressSanitizer" in out["problems"][0], out


def test_four_answers_are_buzzed_in_on():
    out, _con = run("tv", game=Game(boxes=FOUR))
    assert [(d["route"], d["answered"]) for d in out["drive"]] == [("remote", True), ("buzzers", True)]
    # Opening a round is the console's to do, so nothing is told of the game.
    with changed(host._Play, _phase=staticmethod(lambda *_a, **_k: False)):
        out, _con = run("tv", game=Game(boxes=FOUR))
    assert out["result"] == "played" and out["drive"][1]["answered"] is None, out


def test_a_phone_buzzes_only_once_the_console_opens_a_round():
    """The buzzers wait on the phase the console sends, not on a guess about
    how long the join card stays up."""
    class Seen:
        states = [{"phase": "wait"}]
    ph = Seen()
    with changed(host, time=stand_in.clock):
        assert not host._Play._phase(ph, ("buzz",), 30)
        ph.states.append({"phase": "buzz"})
        assert host._Play._phase(ph, ("buzz",), 30)
        ph.states.append({"phase": "answering", "mine": False})
        assert not host._Play._phase(ph, ("answering",), 5, mine=True)
        ph.states.append({"phase": "answering", "mine": True})
        assert host._Play._phase(ph, ("answering",), 5, mine=True)


# ---- who is told what --------------------------------------------------------

def test_the_report_keeps_the_two_apart():
    spec = {"id": GAME, "needs": []}
    with changed(host, shapes=lambda _spec: SHAPES):
        with the_maker(hooks=False):
            lines = host.report(host.test(spec, quiet))
        assert lines[0] == "3 shapes: 2 played, 0 shown dimmed as the listing asks, 0 failed, 1 not tried"
        assert lines[1:] == [host.NOT_THE_GAME, "On %s: %s" % (SHAPES[2]["name"], host.NO_HOOKS)]
        with the_maker(game=Game(answers=False)):
            lines = host.report(host.test(spec, quiet))
        assert lines[0].endswith(" 3 failed, 0 not tried") and len(lines) == 4, lines
        assert host.NOT_THE_GAME not in lines
    with changed(host, program=lambda: None):
        assert host.report(host.test(spec, quiet)) == [host.NOT_THE_GAME, host.NO_PROGRAM]


def test_a_test_that_could_not_be_made_is_no_pass():
    """Not on the command line, whose exit code CI reads, and not among the
    checks a game goes through before it is sent anywhere."""
    def passed(**of_console):
        said = io.StringIO()
        with the_maker(**of_console), contextlib.redirect_stdout(said):
            code = cli.main(["test", GAME])
            check = checks.run_game(scaffold.load_spec(GAME), quiet)[-1]
        assert check["name"] == "shapes" and check["ok"] == (code == 0), (code, check)
        for text in (said.getvalue(), check["output"]):
            assert (host.NOT_THE_GAME in text) == ("game" not in of_console and code != 0), text
        return code == 0

    with changed(card, build=lambda *_a, **_k: ([], HERE)), changed(host, shapes=lambda _spec: SHAPES):
        assert passed()
        assert not passed(hooks=False)
        assert not passed(game=Game(answers=False))


def test_the_model_is_sent_the_games_problems_and_no_others():
    def told(**of_console):
        said = []
        with the_maker(**of_console), changed(agent, source_problems=lambda _text: []), \
                changed(card, build=lambda *_a, **_k: ([], HERE)):
            return agent.check(scaffold.load_spec(GAME), said.append) + ("\n".join(said),)

    for of_console, words in (({"card_games": False}, host.NO_CARD_GAMES),
                              ({"refuses": True}, "refused the game to")):
        problems, built, untried, said = told(**of_console)
        assert problems == [] and built and words in untried, (problems, untried)
        assert host.NOT_THE_GAME in said and words in said        # the person is told
    problems, built, untried, _said = told(game=Game(error="unreachable executed"))
    assert built and untried is None
    assert len(problems) == 1 and "unreachable executed" in problems[0], problems
    # A press it did not answer is for the every-console test to say.
    assert told(game=Game(answers=False))[:3] == ([], True, None)
    assert told()[:3] == ([], True, None)


# ---- playing it by hand ------------------------------------------------------

def test_play_opens_the_console_that_was_chosen():
    for key, profile, panel in (
            ("raspberrypi-zero-2-w-1920x1080", "raspberrypi-zero-2-w.conf", "960x540"),
            ("anbernic-rg40xx-v-640x480", "anbernic-rg40xx-v.conf", "640x480"),
            ("touch-480x320", None, "480x320")):
        with the_maker() as made:
            assert host.play(GAME, key, quiet) is None
            hidden, window = made
            # One console twice: its player given the game, then its window.
            assert (hidden.window, window.window) == (False, True) and hidden.data == window.data
            assert hidden.opened is None and hidden.proc.poll() == 0
            assert window.opened == (GAME, "1") and window.proc.poll() is None
            for con in made:
                named = con.env.get("BRAINO_CONSOLE_PROFILE")
                assert con.panel == panel and (Path(named).name if named else None) == profile, con.env
                # Playing a game opens no page to the network.
                assert con.env["BRAINO_PHONES"] == "0"
            assert host.play(GAME, key, quiet) is None         # again: the old window goes
            assert window.proc.poll() == 0 and made[3].proc.poll() is None
        assert made[3].proc.poll() == 0                        # and the maker closes its own


def test_play_says_why_it_did_not():
    key = "touch-320x240"
    for of_console, words in (
            ({"card_games": False}, host.NO_CARD_GAMES),
            ({"refuses": True}, "refused the game to %s" % host.PLAYER),
            ({"game": Game(error="unreachable executed")}, "could not start the game: error: unr")):
        with the_maker(**of_console) as made:
            why = host.play(GAME, key, quiet)
            assert why and words in why, (of_console, why)
            # The window stays only where the console's own screen says it too.
            assert (made[-1].proc.poll() is None) == ("game" in of_console)
    with the_maker() as made:
        assert "no shape of console called '640x480'" in host.play(GAME, "640x480", quiet)
        (card.folder(GAME) / "game.wasm").unlink()
        assert "has not been built yet" in host.play(GAME, key, quiet)
        assert not made
    with changed(host, program=lambda: None):
        assert host.play(GAME, key, quiet) == host.NO_PROGRAM


def test_a_window_is_the_console_at_a_size_that_fits_a_desk():
    def laid_out(panel):
        w, h = (int(n) for n in panel.split("x"))
        scale = min(w // 320, h // 240)
        return w // scale, h // scale

    offered = host.play_shapes()
    assert len({(s["size"], s["profile"]) for s in offered}) == len(offered)
    for s in offered:
        panel = host.window_panel(s)
        assert laid_out(panel) == laid_out(s["size"]), s["name"]       # what the game is drawn on
        assert panel == s["size"] if s["how"] != "tv" else int(panel.split("x")[0]) <= 960, s["name"]


def test_the_page_offers_each_console_and_says_why_one_did_not_open():
    asked = []

    def play(gid, key, _log, files):
        assert files == {"game.wasm": b"kept"}
        asked.append((gid, key))
        return None if key == keys[0] else "The console refused the game."

    server = ThreadingHTTPServer(("127.0.0.1", 0), maker.Handler)
    port = server.server_address[1]
    threading.Thread(target=server.serve_forever, daemon=True).start()

    def ask(path, body=None):
        request = urllib.request.Request("http://127.0.0.1:%d%s" % (port, path),
                                         headers={"Content-Type": "application/json"},
                                         data=None if body is None else json.dumps(body).encode())
        try:
            with urllib.request.urlopen(request, timeout=30) as reply:
                return reply.status, json.loads(reply.read())
        except urllib.error.HTTPError as e:
            return e.code, json.loads(e.read())

    try:
        with changed(maker, ALLOWED_HOSTS={"127.0.0.1:%d" % port}), changed(host, play=play), \
                changed(versions, card_files=lambda _gid: {"game.wasm": b"kept"}), \
                changed(scaffold, made_games=lambda: [(GAME, scaffold.load_spec(GAME))]):
            offered = ask("/api/state")[1]["shapes"]
            keys = [s["key"] for s in offered]
            assert keys == [s["key"] for s in host.play_shapes()]
            assert all(s["name"] and s["size"] and s["devices"] for s in offered)
            assert ask("/api/play", {"id": GAME, "shape": keys[0]})[0] == 200
            assert ask("/api/play", {"id": GAME, "shape": keys[1]}) == \
                (409, {"error": "The console refused the game."})
            assert ask("/api/play", {"id": GAME, "shape": "640x480"})[0] == 400
    finally:
        server.shutdown()
        server.server_close()
    assert asked == [(GAME, keys[0]), (GAME, keys[1])]


if __name__ == "__main__":
    for name, fn in sorted(globals().items()):
        if name.startswith("test_"):
            fn()
            print("ok", name)
