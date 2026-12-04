"""Local integration: CLI startup, templates to .MSG, and inbound TIC delivery."""

import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
BIN = Path(sys.argv[1]).resolve()
STYLES = ("advanced", "basic", "simple")
TEMPLATE_NAMES = set("""
    announce arealist areasub avail badpwd forward help helpfile info newfecho
    passive pause resume
""".split())
TOKENS = re.compile(r"@+[A-Za-z]+|%[A-Z]+|^>[*+?=-]+<$", re.MULTILINE)


def run(home, *args):
    env = os.environ.copy()
    env.pop("DMTICPATH", None)
    if home is not None:
        env["DMTICPATH"] = str(home)
    result = subprocess.run([BIN, *args], env=env, capture_output=True, timeout=15)
    out = (result.stdout + result.stderr).decode("utf-8")
    if result.returncode:
        raise AssertionError(f"{args} exited {result.returncode}:\n{out}")
    return out


def read_template(path):
    data = path.read_bytes()
    assert b"\r" not in data and data.endswith(b"\n") and not data.startswith(b"\xef\xbb\xbf"), path
    return data.decode("utf-8")


def verify_templates(style):
    texts = {}
    for lang in ("en", "ru"):
        paths = {p.stem: p for p in (ROOT / "templates" / lang / style).glob("*.tpl")}
        assert paths.keys() == TEMPLATE_NAMES, (lang, style)
        texts[lang] = {name: read_template(p) for name, p in paths.items()}
    for name in TEMPLATE_NAMES:
        assert TOKENS.findall(texts["en"][name]) == TOKENS.findall(texts["ru"][name]), (style, name)
    return texts


def setup(home, lang, style):
    shutil.copytree(ROOT / "templates" / lang / style, home / "templates")
    for name in ("DMTAREAS.INI", "DMTLINKS.INI"):
        shutil.copy(ROOT / "examples" / name, home)
    config = (ROOT / "examples/DMTIC.INI.in").read_text(encoding="utf-8")
    language = {"en": "ENGLISH", "ru": "RUSSIAN"}[lang]
    (home / "DMTIC.INI").write_text(config.replace("@LANGUAGE@", language), encoding="utf-8")


def test_template_reply(home, texts):
    run(home, "DEMO")
    run(home, "HAND", "2:999/2", "%HELP", "%INFO")
    messages = [p.read_bytes() for p in (home / "outmail").glob("*.msg")]
    assert len(messages) == 2, home
    for message in messages:
        assert struct.unpack_from("<HH", message, 166) == (2, 1), home  # dest and origin nodes
    bodies = [m[190:].decode("utf-8").replace("\r", "\n") for m in messages]
    heading = next(line for line in texts["helpfile"].splitlines() if line.strip())
    assert any(heading in body for body in bodies), (home, bodies)
    # INFO substitutes the remote address and renders the DEMO subscription row.
    assert any("2:999/2" in body and "DEMO" in body and not re.search(r"@+A\b", body) for body in bodies), home


def test_toss(home):
    data = bytes(range(256))
    inbound = home / "inbound"
    (inbound / "Demo.bin").write_bytes(data)
    fields = ["Area DEMO", "File Demo.bin", "Desc Тест UTF-8", "From 2:999/2",
              "Origin 2:999/2", "Pw EXAMPLE", f"Crc {zlib.crc32(data):08X}", ""]
    (inbound / "sample.Tic").write_bytes("\r\n".join(fields).encode("utf-8"))
    run(home, "TOSS")
    assert (home / "areas/demo/Demo.bin").read_bytes() == data, home
    assert not list(inbound.iterdir()), home


def verify_message_formats():
    source = (ROOT / "src/language.c").read_text(encoding="utf-8")
    literal = re.compile(r'"((?:\\.|[^"\\])*)"')
    conversion = re.compile(r"%(?:[-+ #0]*\d*(?:\.\d+)?[hljztL]*[diouxXeEfFgGaAcspn%])")

    def entries(language):
        table = source.split(f"char *{language}[]={{", 1)[1].split("};", 1)[0]
        return literal.findall(table)

    english, russian = entries("english"), entries("russian")
    assert len(english) == len(russian) == 106
    for index, (en, ru) in enumerate(zip(english, russian)):
        assert conversion.findall(en) == conversion.findall(ru), (index, en, ru)


verify_message_formats()
assert "Syntax:  dmtic command" in run(None, "--help")
with tempfile.TemporaryDirectory(prefix="dmtic-") as temp:
    for style in STYLES:
        texts = verify_templates(style)
        for lang in ("en", "ru"):
            home = Path(temp) / f"{lang}-{style}"
            setup(home, lang, style)
            test_template_reply(home, texts[lang])
            if style == "basic":
                test_toss(home)
print("PASS: help, six template bundles with .MSG replies, and English/Russian TIC delivery")
