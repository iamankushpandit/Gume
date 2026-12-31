# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
#
# Part of Braino! -- https://github.com/iamankushpandit/Gume
# Free software under GPL-3.0-or-later. Reusing any part of this file, in
# any work, must keep this notice, credit iamankushpandit as the
# author, and stay under the same licence with corresponding source
# offered. See LICENSE and NOTICE.md.

"""Holds a value to a JSON schema: the few words of the standard that
schema.json uses, and a fault for any other, so that a rule nobody checks
cannot be written there."""

import json
import re
from pathlib import Path

SCHEMA = json.loads((Path(__file__).with_name("schema.json")).read_text(encoding="utf-8"))
_KNOWN = {"$schema", "$id", "$defs", "$ref", "type", "const", "enum", "pattern", "minLength", "maxLength", "minimum",
          "maximum", "minItems", "maxItems", "uniqueItems", "items", "required", "properties", "additionalProperties",
          "propertyNames", "maxProperties", "oneOf"}
_TYPES = {"object": dict, "array": list, "string": str, "integer": int, "boolean": bool}


def resolve(rule):
    while "$ref" in rule:
        rule = SCHEMA["$defs"][rule["$ref"].rsplit("/", 1)[1]]
    return rule


def _is(value, kind):
    return isinstance(value, _TYPES[kind]) and not (kind == "integer" and isinstance(value, bool))


def faults(value, rule=None, at=""):
    """[(path, what is wrong, the rule's own word for it, what it asks)]."""
    rule = resolve(SCHEMA if rule is None else rule)
    unknown = set(rule) - _KNOWN
    if unknown:
        raise ValueError("schema.json uses %s, which shape.py does not check" % ", ".join(sorted(unknown)))
    if "oneOf" in rule:
        tries = [faults(value, r, at) for r in rule["oneOf"]]
        return [] if sum(not t for t in tries) == 1 else min(tries, key=len) or [(at, "is two things at once", "oneOf", None)]
    if "type" in rule and not _is(value, rule["type"]):
        return [(at, "must be %s" % {"object": "a group of fields", "array": "a list", "string": "words", "integer": "a whole number", "boolean": "yes or no"}[rule["type"]], "type", rule["type"])]
    if "const" in rule and (value != rule["const"] or isinstance(value, bool)):
        return [(at, "must be %s" % rule["const"], "const", rule["const"])]
    if "enum" in rule and not any(type(value) is type(v) and value == v for v in rule["enum"]):
        return [(at, "must be one of: %s" % ", ".join(str(v) or "nothing" for v in rule["enum"]), "enum", rule["enum"])]
    out = []

    def bad(why, word, where=at):
        out.append((where, why, word, rule.get(word)))
    if isinstance(value, str):
        if len(value) < rule.get("minLength", 0):
            bad("is too short" if value else "is empty", "minLength")
        if len(value) > rule.get("maxLength", len(value)):
            bad("is %d letters, and there is room for %d" % (len(value), rule["maxLength"]), "maxLength")
        if "pattern" in rule and not re.search(rule["pattern"].replace("$", r"\Z") if rule["pattern"].endswith("$") and not rule["pattern"].endswith("\\$") else rule["pattern"], value):
            bad("is not written as it has to be", "pattern")
    elif isinstance(value, int):
        if value < rule.get("minimum", value):
            bad("is %d, and the least is %d" % (value, rule["minimum"]), "minimum")
        if value > rule.get("maximum", value):
            bad("is %d, and the most is %d" % (value, rule["maximum"]), "maximum")
    elif isinstance(value, list):
        if len(value) < rule.get("minItems", 0):
            bad("must hold %d at the least, and %d %s here" % (rule["minItems"], len(value), "is" if len(value) == 1 else "are"), "minItems")
        if len(value) > rule.get("maxItems", len(value)):
            bad("can hold %d, and %d are here" % (rule["maxItems"], len(value)), "maxItems")
        if rule.get("uniqueItems") and any(v in value[:i] for i, v in enumerate(value)):
            bad("has the same thing twice", "uniqueItems")
        for i, v in enumerate(value):
            out += faults(v, rule.get("items", {}), "%s/%d" % (at, i))
    elif isinstance(value, dict):
        for name in rule.get("required", ()):
            if name not in value:
                bad("is missing", "required", "%s/%s" % (at, name))
        if len(value) > rule.get("maxProperties", len(value)):
            bad("can hold %d, and %d are here" % (rule["maxProperties"], len(value)), "maxProperties")
        named = rule.get("properties", {})
        for name, v in value.items():
            where = "%s/%s" % (at, name)
            if not isinstance(name, str) or ("propertyNames" in rule and faults(name, rule["propertyNames"])):
                bad("is not a name that can be used here", "propertyNames", where)
            elif name in named:
                out += faults(v, named[name], where)
            elif rule.get("additionalProperties", True) is False:
                bad("is not a part of a game's description", "additionalProperties", where)
            elif isinstance(rule.get("additionalProperties"), dict):
                out += faults(v, rule["additionalProperties"], where)
    return out
