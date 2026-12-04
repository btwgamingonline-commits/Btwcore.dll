"""Check the current MyGUI options against the pinned engine and user config."""
import configparser
from collections import Counter
from pathlib import Path
import sys
import xml.etree.ElementTree as XML

root=Path(__file__).resolve().parents[1]
sdk=Path(sys.argv[1])
cfg=root/"client/config/settings.cfg"
defaults=configparser.ConfigParser(interpolation=None)
defaults.read([sdk/"files/settings-default.cfg",cfg],encoding="utf-8-sig")
xml=XML.parse(root/"client/resources/mygui/openmw_settings_window.layout")
names=Counter(w.get("name") for w in xml.iter("Widget") if w.get("name"))
active={}
for widget in xml.iter("Widget"):
    settings={v.get("key"):v.get("value") for v in widget.findall("UserString")}
    kind=settings.get("SettingType")
    if kind not in ("CheckButton","Slider"):
        continue
    assert widget.find("Property[@key='Enabled'][@value='false']") is None
    entry=(settings["SettingCategory"],settings["SettingName"])
    assert defaults.has_option(*entry),entry
    if "SettingLabelWidget" in settings:
        assert names[settings["SettingLabelWidget"]]==1 and settings["SettingLabelCaption"].count("%s")==1
    active.setdefault(entry,[]).append(settings)
for key in (("GUI","scaling factor"),("Terrain","distant terrain"),("Shadows","enable shadows"),("Camera","head bobbing")):
    assert key in active,key
dist=active[("Camera","viewing distance")]
assert len(dist)==2 and {int(slider["SettingMax"]) for slider in dist}=={10000,163840}
assert defaults.getint("Camera","viewing distance")==95902 and defaults.getboolean("Terrain","distant terrain")
if len(sys.argv)>2:
    old=Path(sys.argv[2]).read_bytes()
    assert old.replace(b"distant terrain = false",b"distant terrain = true",1)==cfg.read_bytes()
print("PASS",sum(map(len,active.values())),"editable controls, distance slider ranges and exact user configuration delta")
