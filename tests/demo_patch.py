"""Validate the actual bundled Rack patch, not a synthetic fixture."""
import json
import math
from pathlib import Path
import re
import subprocess

root = Path(__file__).resolve().parents[1]
patch = json.loads(subprocess.check_output(
    ["tar", "--zstd", "-xOf", str(root / "patches/Gemina Basic.vcv"), "./patch.json"]
))
source = (root / "src/MetchaGemina.cpp").read_text()
manifest = json.loads((root / "plugin.json").read_text())
def ids(enum, sentinel):
    block = re.search(r"enum " + enum + r"\s*\{(.*?)\};", source, re.S).group(1)
    block = re.sub(r"//[^\n]*", "", block)
    names = [name.strip() for name in block.split(",") if name.strip()]
    assert names.pop() == sentinel
    return dict(zip(names, range(len(names))))

params = ids("ParamId", "PARAMS_LEN")
inputs = ids("InputId", "INPUTS_LEN")
outputs = ids("OutputId", "OUTPUTS_LEN")
modules = {m["id"]: m for m in patch["modules"]}
geminas = {i: m for i, m in modules.items() if m["plugin"] == manifest["slug"]}
assert set(geminas) == {3, 7, 10}
assert all(m["plugin"] in ("Core", "Fundamental", manifest["slug"]) for m in modules.values())
# Original, hand-tuned demo values, expressed by control name.
expected = {
    3: {"SHAPE1_PARAM": .25, "SHAPE2_PARAM": .3, "FOLD_PARAM": .1,
        "FM2_TO_1_PARAM": .08, "RATIO_PARAM": 2/3, "SHAPE1_ATT_PARAM": .45,
        "SHAPE2_ATT_PARAM": .35},
    7: {"SHAPE1_PARAM": .35, "RATIO_PARAM": .5, "SHAPE1_ATT_PARAM": .5,
        "SHAPE2_ATT_PARAM": .4},
    10: {"PITCH_PARAM": -2, "SHAPE2_PARAM": .1148594468832016,
         "RATIO_PARAM": 8/15, "SHAPE1_ATT_PARAM": .2},
}
for i, m in geminas.items():
    assert m["version"] == manifest["version"] and m["model"] == manifest["modules"][0]["slug"]
    values = {p["id"]: p["value"] for p in m["params"]}
    assert len(m["params"]) == len(values) == len(params)
    assert set(values) == set(params.values())
    for name, index in params.items():
        default = 1 if name.endswith("_ATT_PARAM") else 0
        assert math.isclose(values[index], expected[i].get(name, default), abs_tol=1e-6), (i, name)
    data = m["data"]
    assert data["loadedSlot"] == data["slot"] and data["controlTooltips"] is True
    assert data["randomAmount"] == 100 and data["recentPresets"] == []
    assert len(data["presets"]) == 384

cables = patch["cables"]
assert len({c["id"] for c in cables}) == len(cables) == 30
assert all(c["inputModuleId"] in modules and c["outputModuleId"] in modules for c in cables)
assert len({(c["inputModuleId"], c["inputId"]) for c in cables}) == len(cables)
actual_in = {(c["outputModuleId"], c["outputId"], c["inputModuleId"], c["inputId"])
             for c in cables if c["inputModuleId"] in geminas}
expected_in = {(1, 1, 3, inputs["VOCT1_INPUT"]),
               (1, 2, 7, inputs["VOCT1_INPUT"]),
               (1, 3, 10, inputs["VOCT1_INPUT"]),
               (2, 0, 3, inputs["SHAPE1_INPUT"]),
               (2, 1, 3, inputs["SHAPE2_INPUT"]),
               (2, 0, 7, inputs["SHAPE1_INPUT"]),
               (2, 1, 7, inputs["SHAPE2_INPUT"]),
               (2, 1, 10, inputs["SHAPE1_INPUT"])}
assert actual_in == expected_in
actual_out = {(c["outputModuleId"], c["outputId"], c["inputModuleId"], c["inputId"])
              for c in cables if c["outputModuleId"] in geminas}
assert actual_out == {(3, outputs["MAIN_OUTPUT"], 8449758723934310, 3),
                      (7, outputs["MAIN_OUTPUT"], 8, 3),
                      (10, outputs["MAIN_OUTPUT"], 12, 1)}
device = modules[patch["masterModuleId"]]
assert device["model"] == "AudioInterface2"
assert device["data"]["audio"] == {"inputOffset": 0, "outputOffset": 0}
assert {(c["outputModuleId"], c["outputId"], c["inputId"])
        for c in cables if c["inputModuleId"] == device["id"]} == {(13, 0, 0), (14, 0, 1)}
print("PASS: actual Gemina Basic patch — 3 modules, 29 controls each, eight CV connections, three audio outputs, stereo routing and portable audio")
