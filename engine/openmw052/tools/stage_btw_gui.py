"""Stage the BTW layouts used by the OpenMW 0.52 host."""

import argparse
from pathlib import Path
from zipfile import ZipFile
import xml.etree.ElementTree as ET


AUCTION = 'btw_auction165.layout'
OPTIONAL_LAYOUTS = (
    'btw_drop_confirm_native.layout',
    'btw_skills.layout',
    'btw_spellforge_native.layout',
    'btw_spellforge_window141_native.layout',
)
PROFILE_FILES = {
    'resources/version': 'tes3mp-protocol-default.version',
    'resources/mygui/tes3mp-client-default.cfg': 'tes3mp-client-default.cfg',
}


def read_member(archive, name):
    member = archive.getinfo(name)
    if member.file_size > 256 * 1024:
        raise ValueError(f'Unexpected resource size in {name}')
    return archive.read(member)


def read_layout(archive, name):
    layout = ET.fromstring(read_member(archive, 'resources/mygui/' + name))
    if layout.tag != 'MyGUI' or layout.get('type') != 'Layout':
        raise ValueError(f'Expected a MyGUI layout in {name}')
    return layout


def stage(archive_path, destination, profile_dir=None):
    with ZipFile(archive_path) as archive:
        members = archive.namelist()
        if len(set(map(str.casefold, members))) != len(members):
            raise ValueError('The ZIP contains duplicate Windows paths')
        layout = read_layout(archive, AUCTION)
        root, = layout.findall('Widget')
        if root.get('name') != 'BAAuctionRoot80':
            raise ValueError('Unexpected auction layout root')
        root.set('name', '_Main')
        root.set('skin', 'MW_Box')
        textures = {}
        for widget in layout.iter('Widget'):
            if widget.get('skin') == 'MW_Button_Transp_Right_Border':
                widget.set('skin', 'MW_Button')
            for prop in list(widget.findall('Property')):
                texture = prop.get('value', '')
                if prop.get('key') != 'ImageTexture' or not texture.startswith('textures/btwauction/'):
                    continue
                target = Path(texture)
                if '..' in target.parts or '\\' in texture or ':' in texture:
                    raise ValueError(f'Invalid texture path in {AUCTION}')
                member = 'resources/vfs/' + texture
                if member in members:
                    textures[target] = read_member(archive, member)
                else:
                    widget.remove(prop)

        layouts = {'btw052_auction.layout': layout}
        for name in OPTIONAL_LAYOUTS:
            if 'resources/mygui/' + name in members:
                layouts[name] = read_layout(archive, name)
        profiles = {}
        if profile_dir is not None:
            for name, target in PROFILE_FILES.items():
                if name in members:
                    profiles[target] = read_member(archive, name)

    gui = destination / 'mygui'
    gui.mkdir(parents=True, exist_ok=True)
    for name, layout in layouts.items():
        with (gui / name).open('xb') as output:
            ET.ElementTree(layout).write(output, encoding='utf-8', xml_declaration=True)
    for relative, data in textures.items():
        path = destination / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        with path.open('xb') as output:
            output.write(data)
    if profiles:
        profile_dir.mkdir(parents=True, exist_ok=True)
        for name, data in profiles.items():
            with (profile_dir / name).open('xb') as output:
                output.write(data)
    return len(layouts), len(textures)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path)
    parser.add_argument('destination', type=Path)
    parser.add_argument('--profile-dir', type=Path, help='stage the archive’s default TES3MP profile here')
    args = parser.parse_args()
    try:
        layouts, textures = stage(args.archive, args.destination, args.profile_dir)
    except (OSError, KeyError, ValueError, ET.ParseError) as error:
        parser.exit(1, f'{error}\n')
    print(f'Staged {layouts} BTW layouts and {textures} auction textures')


if __name__ == '__main__':
    main()
