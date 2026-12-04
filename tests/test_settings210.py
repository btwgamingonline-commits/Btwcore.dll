"""Check every actual widget against TES3MP defaults and verify the two-cell profile."""
import argparse
import configparser
import importlib.util
import re
from pathlib import Path
import xml.etree.ElementTree as XML
from collections import Counter

root=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location("profile",root/"tools/set_view_distance210.py")
module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)

def run(sdk,user):
    config=configparser.ConfigParser(interpolation=None)
    config.read(sdk/"files/settings-default.cfg",encoding="utf-8")
    window=XML.parse(root/"client/resources/mygui/openmw_settings_window.layout")
    if user:config.read(user,encoding="utf-8-sig")
    controls=0;labels=Counter(e.get("name") for e in window.iter("Widget") if e.get("name"))
    assert max(labels.values())==1
    counts=Counter(); sliders={}
    for element in window.iter("Widget"):
        props={v.get("key"):v.get("value") for v in element.findall("UserString")}
        kind=props.get("SettingType")
        if kind not in ("CheckButton","Slider"):continue
        section,name=props["SettingCategory"],props["SettingName"]
        assert config.has_option(section,name) or (not user and (section,name)==("Camera","hand bobbing")),(section,name)
        controls+=1;counts[name]+=1
        if props.get("SettingLabelWidget"):
            assert labels[props["SettingLabelWidget"]]==1 and props["SettingLabelCaption"].count("%s")==1
        if name=="viewing distance":sliders[element.get("name")]=(float(props["SettingMin"]),float(props["SettingMax"]))
    assert counts["scaling factor"]==counts["distant terrain"]==1 and counts["head bobbing"]==counts["hand bobbing"]==1
    assert sliders=={"RenderingDistanceSlider":(2048,10000),"LargeRenderingDistanceSlider":(4096,163840)}
    if user:
        raw=user.read_bytes()
        changed=module.updated(raw)
        assert changed==raw.replace(b"viewing distance = 6000",b"viewing distance = 16384",1).replace(b"distant terrain = false",b"distant terrain = true",1)
        assert module.updated(changed)==changed
    edge=b"\xef\xbb\xbf[Terrain]\r\ndistant terrain  = false # water\r\n[GUI]\r\nscaling factor = 1.0"
    result=module.updated(edge)
    assert result==edge.replace(b"false",b"true")+b"\r\n[Camera]\r\nviewing distance = 16384\r\n"
    print(f"PASS {controls} settings bindings, unique widgets and labels, native ranges, profile preserves comments, BOM, CRLF and other settings")
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("sdk",type=Path);p.add_argument("user",type=Path,nargs="?")
    a=p.parse_args();run(a.sdk,a.user)
