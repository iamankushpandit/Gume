"""The write, check, repair loop with a stand-in for the model:

    python tools/game_maker/test_loop.py

Needs a clang with the wasm32 target (card.find_clang()); says so and passes
over itself where there is none. It scaffolds a game of its own, has a
stand-in answer with a file that does not compile and then with the one edit
that mends it, and takes the game out again. Where a PC build with card games
is named in BRAINO_HOST_BIN, the mended game is also opened in it.
"""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import agent     # noqa: E402
import card      # noqa: E402
import model     # noqa: E402
import scaffold  # noqa: E402

SPEC = {"title": "Zz Loop Test", "subtitle": "Press the square.",
        "blurb": "The game maker's own test game.", "idea": "A square to press.", "needs": []}


def test_a_broken_answer_is_mended_by_one_edit():
    spec, _files = scaffold.create(SPEC, lambda _l: None)
    gid = spec["id"]
    try:
        name = scaffold.source_path(gid).name
        good = scaffold.without_notice(scaffold.source_path(gid).read_text(encoding="utf-8"))
        line = "    best = braino_score_get();\n"
        assert line in good
        broken = good.replace(line, line + "    polish_the_square();\n")
        answers = ["```c\n// FILE: %s\n%s```\n" % (name, broken),
                   "// FILE: %s\n<<<<<<< SEARCH\n%s    polish_the_square();\n=======\n%s"
                   ">>>>>>> REPLACE\n" % (name, line, line)]
        asked = []

        def chat(_key, messages, _log, **_kw):
            asked.append(messages[-1]["content"])
            return answers[len(asked) - 1], {"tokens": 1, "seconds": 0.0, "tokens_per_second": 1.0}
        real = model.chat, model.estimate
        model.chat, model.estimate = chat, lambda *_a: None
        try:
            record = agent.make(gid, lambda _l: None, model_name="small")
        finally:
            model.chat, model.estimate = real
        assert record["ok"], record
        assert [r["result"] for r in record["rounds"]][1] == "passed"
        assert "polish_the_square" in asked[1] and "SEARCH" in asked[1]
        assert "%s:" % name in asked[1]                 # the compiler's line, by number
        text = scaffold.source_path(gid).read_text(encoding="utf-8")
        assert scaffold.without_notice(text) == good
        assert "SPDX-License-Identifier" in text        # the notice was put back
        assert (card.folder(gid) / "game.wasm").exists() and (card.folder(gid) / "saves").is_dir()
    finally:
        scaffold.remove(gid, lambda _l: None)


if __name__ == "__main__":
    if not card.find_clang():
        print("skipped: no clang with the wasm32 target on this computer")
        sys.exit(0)
    test_a_broken_answer_is_mended_by_one_edit()
    print("ok test_a_broken_answer_is_mended_by_one_edit")
