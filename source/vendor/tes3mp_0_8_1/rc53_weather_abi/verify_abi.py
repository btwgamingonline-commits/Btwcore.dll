"""Repeatable RC53 weather ABI evidence for the exact supplied Win64 client.

This inspects PE bytes and primary source snapshots. It never loads the client
and does not claim an in-game Windows execution.
"""
from pathlib import Path
import hashlib
import json
import struct
import sys

import capstone
import pefile


HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
EXE = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / 'client/BTWmp-Skills-Native.exe'
OUT = Path(sys.argv[2]) if len(sys.argv) > 2 else ROOT / 'docs/WEATHER_ABI_RC12_53.json'
EXPECTED_SHA = '84ba024348c281cfcc5cb55a6c288a2f5f9befa7f124b4db5ab77fa2c631a133'

# Each tuple is an independently located native instruction or contiguous
# sequence, with its literal bytes retained to make every offset reviewable.
SITES = [
    ('WeatherManager::update preserves this in RSI', 0x30a34d, '488bf1'),
    ('WeatherManager::update tests next weather against -1', 0x30a65a, '83be40010000ff'),
    ('WeatherManager::update reads current weather for calculateResult', 0x30a667, '8b963c010000'),
    ('WeatherManager::update reads current weather for settings index', 0x30a672, '4863863c010000'),
    ('WeatherManager::update reads next weather for settings index', 0x30a770, '48638640010000'),
    ('WeatherManager::update forms 1 - transitionFactor', 0x30a72b, 'f30f5c8e34010000'),
    ('WeatherManager::update copies result wind to manager wind', 0x30a884, '8b86f80100008986e8000000'),
    ('WeatherManager::update copies result storm to manager storm', 0x30a8a8, '0fb69e18020000889ef4000000'),
    ('WeatherManager::update writes storm direction XY', 0x30aa0b, 'f20f1186f8000000'),
    ('WeatherManager::update writes storm direction Z', 0x30aa13, 'f30f11b600010000'),
    ('WeatherManager::update passes owned WeatherResult to SkyManager', 0x30ad4f, '488d9658010000488bc8e8c269d5ff'),
    ('WeatherManager::update fetches native SkyManager', 0x30ad46, '488b4e08e8d143d3ff'),
    ('RenderingManager::getSkyManager native field', 0x3f120, '488b81c8000000c3'),
    ('RenderingManager ctor passes master Camera to SkyManager', 0x3a295, '498bbfc8000000498b4f204881c1a8000000ff154b027500488bd0488bcfe888640200'),
    ('SkyManager::setCamera shared ICF setter', 0x60740, '48895108c3'),
    ('SkyManager::setStormDirection writes XYZ', 0x61340, 'f20f1002f20f1181dc0000008b42088981e4000000c3'),
    ('SkyManager::setWeather reads result storm and saves own storm', 0x61a11, '0fb686c00000008883c9000000'),
    ('SkyManager::setWeather reads result cloud speed and saves own speed', 0x625f9, '8b86b000000089832c010000'),
    ('SkyManager::update duration argument XMM1 retained as XMM6', 0x62bdd, '0f28f1488bf9'),
    ('SkyManager::update enabled flag gate', 0x62be3, '80b9d001000000'),
    ('SkyManager::update tests storm flag', 0x62c3c, '80bfc900000000'),
    ('SkyManager::update passes native storm vector to makeRotate', 0x62c60, '4c8d87dc000000'),
    ('SkyManager::update writes CloudNode quaternion', 0x62c75, '488b5f38488d8b08010000488d5517ff1506697200'),
    ('SkyManager::update writes non-storm identity quaternion', 0x62e87, '488d8b08010000ff15fc667200'),
    ('SkyManager::update multiplies duration by native cloud speed', 0x62e9d, '0f28c6f30f59872c010000'),
    ('SkyManager::update multiplies by exact 0.003 double constant', 0x62eaf, 'f20f590d496c7300'),
    ('SkyManager::update reads cloud timer', 0x62eb7, 'f30f1087d4000000'),
    ('SkyManager::update writes cloud timer', 0x62eca, 'f30f118fd4000000'),
    ('SkyManager::setSunDirection reads Sun and its PAT', 0x613e8, '488b9b88000000f30f5ef0488b4b10'),
    ('SkyManager::setSunDirection writes PAT double position X', 0x61423, 'f20f1181f0000000'),
    ('SkyManager::setSunDirection writes PAT double position Y', 0x6142e, 'f20f1181f8000000'),
    ('SkyManager::setSunDirection writes PAT double position Z', 0x6143a, 'f20f118100010000'),
    ('SkyManager::setSunDirection copies PAT quaternion', 0x61482, '488d8b08010000ff1501817200'),
    ('Camera inverse native MSVC member sret call', 0x5730e, '488d542440488bcfff15ec247300'),
    ('Matrixd getTrans native MSVC member sret call', 0x5731d, '488d542428488bc8ff15c5287300'),
    ('Rendering update invokes Sky update before camera update', 0x43120, 'e88bfa0100'),
    ('Rendering update invokes logical camera update, not matrix setter', 0x43230, 'e85b530400'),
    ('Master camera update callback complete relocation-free stolen prologue', 0x86eb0, '488bc448895820555657488d6c2480'),
    ('Master camera callback preserves camera node argument RDX in RSI', 0x86ee7, '488bf2'),
    ('Master camera callback traverses children first', 0x86f08, 'ff154a2d7000'),
    ('Master camera callback obtains native Camera from callback plus 0x10', 0x86f0e, '488b7f10'),
    ('Master camera callback invokes getPosition after traversal', 0x86f3b, 'e8400b0000'),
    ('Master camera callback passes position and saved camera node to matrix setter', 0x8704d, '488d542450488bce'),
    ('Master camera callback writes current view matrix before return', 0x87073, 'ff15ff1a7000'),
]

IMPORTS = {
    0x789808: '?getInverseViewMatrix@Camera@osg@@QEBA?AVMatrixd@2@XZ',
    0x789bf0: '?getTrans@Matrixd@osg@@QEBA?AVVec3d@2@XZ',
    0x78a4f8: '?getCamera@View@osg@@QEAAPEAVCamera@2@XZ',
    0x788b78: '?setViewMatrixAsLookAt@Camera@osg@@QEAAXAEBVVec3d@2@00@Z',
    0x789c58: '?traverse@Callback@osg@@QEAA_NPEAVObject@2@0@Z',
}


def main():
    data = EXE.read_bytes()
    assert hashlib.sha256(data).hexdigest() == EXPECTED_SHA, 'Wrong executable'
    pe = pefile.PE(data=data)
    assert pe.FILE_HEADER.Machine == 0x8664, 'Not Win64 AMD64'
    base = pe.OPTIONAL_HEADER.ImageBase
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
    evidence = []
    for description, rva, encoded in SITES:
        raw = bytes.fromhex(encoded)
        assert pe.get_data(rva, len(raw)) == raw, (description, hex(rva))
        instructions = list(md.disasm(raw, base + rva))
        assert sum(i.size for i in instructions) == len(raw), description
        evidence.append({'description': description, 'rva': hex(rva), 'bytes': encoded,
                         'instructions': [i.mnemonic + ' ' + i.op_str for i in instructions]})
    imports = {i.address - base: (d.dll.decode(), (i.name or b'').decode())
               for d in pe.DIRECTORY_ENTRY_IMPORT for i in d.imports}
    for rva, symbol in IMPORTS.items():
        assert imports[rva] == ('osg.dll', symbol), (hex(rva), symbol)
    functions = {(x.struct.BeginAddress, x.struct.EndAddress) for x in pe.DIRECTORY_ENTRY_EXCEPTION}
    assert (0x30a300, 0x30aea6) in functions
    assert (0x61720, 0x6270f) in functions
    assert (0x42fa0, 0x4337e) in functions
    assert (0x86eb0, 0x870a2) in functions
    callback_unwind = next(x.struct.UnwindData for x in pe.DIRECTORY_ENTRY_EXCEPTION
                           if x.struct.BeginAddress == 0x86eb0)
    assert callback_unwind == 0x868ee0
    unwind_bytes = '192c0b001e7816001a68170016343700160130000a70096008500000986b730050010000'
    assert pe.get_data(callback_unwind, len(bytes.fromhex(unwind_bytes))) == bytes.fromhex(unwind_bytes)
    # Exact callback RTTI proves this is not another camera's LookAt caller.
    assert struct.unpack('<Q', pe.get_data(0x79d808, 8))[0] == base + 0x86eb0
    assert struct.unpack('<Q', pe.get_data(0x79d800, 8))[0] == base + 0x8099a8
    locator = struct.unpack('<6I', pe.get_data(0x8099a8, 24))
    assert locator[0] == 1 and locator[5] == 0x8099a8
    callback_type = pe.get_string_at_rva(locator[3] + 16).decode()
    assert callback_type == '.?AVUpdateRenderCameraCallback@?A0x46649119@@'
    assert struct.unpack('<d', pe.get_data(0x799b00, 8))[0] == 0.003
    assert struct.unpack('<f', pe.get_data(0x799b40, 4))[0] == 1000.0
    calls = []
    for section in pe.sections:
        if not section.Name.startswith(b'.text'):
            continue
        raw = section.get_data()
        cursor = 0
        while True:
            cursor = raw.find(b'\xe8', cursor)
            if cursor < 0:
                break
            rva = section.VirtualAddress + cursor
            cursor += 1
            if cursor + 4 <= len(raw) and rva + 5 + struct.unpack('<i', raw[cursor:cursor+4])[0] == 0x61720:
                calls.append(rva)
    assert calls == [0x30ad59], calls

    provenance = json.loads((HERE / 'PROVENANCE.json').read_text())
    for row in provenance:
        assert hashlib.sha256((HERE / row['path']).read_bytes()).hexdigest() == row['sha256'], row['path']
    sky = (HERE / 'apps__openmw__mwrender__sky.cpp').read_text()
    weather = (HERE / 'apps__openmw__mwworld__weather.cpp').read_text()
    matrix = (HERE / 'osg365__Matrixd').read_text()
    camera = (HERE / 'apps__openmw__mwrender__camera.cpp').read_text()
    assert camera.index('traverse(node, nv);') < camera.index('mCamera->updateCamera(cam);')
    update_camera = camera.split('void Camera::updateCamera(osg::Camera *cam)', 1)[1].split('void Camera::updateHeadBobbing', 1)[0]
    assert 'cam->setViewMatrixAsLookAt(position, position + forward, up);' in update_camera
    assert 'mCloudAnimationTimer += duration * mCloudSpeed * 0.003;' in sky
    assert 'calculateTransitionResult(1 - mTransitionFactor, gameHour);' in weather
    assert 'Vec3d(_mat[3][0],_mat[3][1],_mat[3][2])' in matrix
    names = ['Clear', 'Cloudy', 'Foggy', 'Overcast', 'Rain', 'Thunderstorm', 'Ashstorm', 'Blight', 'Snow', 'Blizzard']
    assert [weather.index('addWeather("'+name+'"') for name in names] == sorted(weather.index('addWeather("'+name+'"') for name in names)

    result = {
        'release': 'RC12.53', 'status': 'PASS', 'exe': EXE.name, 'sha256': EXPECTED_SHA,
        'proof_kind': 'Exact PE disassembly plus pinned primary-source snapshots; no Windows runtime execution',
        'weather_manager': {
            'update_rva': '0x30a300', 'setWeather_call_rva': '0x30ad59', 'return_rva': '0x30ad5e',
            'only_direct_setWeather_caller': True, 'result_offset': '0x158',
            'rendering_ptr_offset': '0x8', 'rendering_sky_ptr_offset': '0xc8',
            'current_weather_offset': '0x13c', 'next_weather_offset': '0x140',
            'next_weather_none': -1, 'transition_factor_offset': '0x134',
            'next_profile_weight': 'next>=0 ? 1-transitionFactor : 0; texture blend is separately nonlinear',
            'blended_wind_offset': '0xe8', 'storm_flag_offset': '0xf4', 'storm_direction_offset': '0xf8',
            'owner_recovery_guard': 'On the native call only: result-0x158, readable region, then manager+8 -> rendering+c8 must equal live SkyManager; validate current and next IDs before use',
            'weather_ids': {str(i): name for i, name in enumerate(names)},
        },
        'weather_result': {
            'cloud_texture_offset': '0x0', 'next_cloud_texture_offset': '0x20', 'cloud_blend_offset': '0x40',
            'fog_rgba_offset': '0x44', 'ambient_rgba_offset': '0x54', 'sky_rgba_offset': '0x64',
            'sun_rgba_offset': '0x74', 'sun_disc_rgba_offset': '0x84',
            'wind_speed_offset': '0xa0', 'base_wind_speed_offset': '0xa4',
            'current_wind_speed_offset': '0xa8', 'next_wind_speed_offset': '0xac',
            'cloud_speed_offset': '0xb0', 'night_flag_offset': '0xb8',
            'night_fade_offset': '0xbc', 'storm_flag_offset': '0xc0',
            'id_fields': 'No weather IDs exist in WeatherResult',
        },
        'sky_manager': {
            'camera_ptr_offset': '0x8', 'cloud_node_ptr_offset': '0x38', 'sun_ptr_offset': '0x88',
            'created_offset': '0xc8', 'storm_flag_offset': '0xc9',
            'cloud_timer_offset': '0xd4', 'storm_direction_offset': '0xdc',
            'cloud_speed_offset': '0x12c', 'enabled_offset': '0x1d0',
            'update_rva': '0x62bb0', 'cloud_timer_formula': 'float timer += duration_seconds * native_blended_cloud_speed * double(0.003)',
            'cloud_timer_wrap': 'None in native source or verified update sequence',
            'sun_direction_route': 'SkyManager+0x88 -> Sun+0x10 -> PAT+0xf0: three doubles; normalize to get direction toward sun',
            'sun_distance': 1000.0, 'pat_position_offset': '0xf0', 'pat_attitude_offset': '0x108',
            'pat_attitude_type': 'osg::Quat, four doubles x,y,z,w; native identity when not in storm',
            'cloud_rotation': 'CloudNode PAT makeRotate((0,1,0),stormDirection); identity outside storms',
            'camera_relative_transform': 'Native sky only clears modelview translation; orientation remains in modelview, as shown in primary CameraRelativeTransform source',
        },
        'camera_inverse': {
            'iat_rva': '0x789808', 'symbol': IMPORTS[0x789808],
            'verified_member_sret_signature': 'void* (const void* camera /*RCX*/, double* out16 /*RDX*/); RAX returns out16',
            'matrix_doubles': 16, 'eye_indices': [12, 13, 14],
            'layout_source': 'OpenSceneGraph-3.6.5 Matrixd::_mat[4][4] and getTrans()',
            'matrix_destructor': 'Matrixd inline destructor is empty in pinned source',
        },
        'current_frame_camera_callback': {
            'entry_rva': '0x86eb0', 'end_rva': '0x870a2',
            'native_unwind_rva': hex(callback_unwind), 'native_unwind_hex': unwind_bytes,
            'rtti_type': callback_type, 'vtable_rva': '0x79d808',
            'native_abi': 'void(callbackThis RCX, osgCameraNode RDX, NodeVisitor R8); no hidden sret',
            'inlined_method': 'MWRender::Camera::updateCamera(osg::Camera*) is inlined into this callback',
            'stolen_length': 15, 'stolen_hex': '488bc448895820555657488d6c2480',
            'relocation': 'All stolen instructions complete; no RIP-relative operand or branch',
            'traverse_call_rva': '0x86f08', 'native_camera_member_offset': '0x10',
            'getPosition_call_rva': '0x86f3b', 'getPosition_target_rva': '0x87a80',
            'setViewMatrixAsLookAt_call_rva': '0x87073', 'setViewMatrixAsLookAt_iat_rva': '0x788b78',
            'snapshot_order': 'Call original callback completely, then validate camera node argument against SkyManager camera and read its fresh inverse view matrix',
            'rejected_earlier_stages': 'Sky update call 0x43120 and logical Camera::update call 0x43230 occur in RenderingManager::update before this OSG update callback writes the master matrix',
            'runtime_boundary': 'This proves exact code/ABI/order only; native hook ownership, unwind registration and live camera identity still require their separate runtime checks',
        },
        'imports': [{'iat_rva': hex(r), 'dll': 'osg.dll', 'symbol': s} for r, s in IMPORTS.items()],
        'evidence': evidence, 'source_snapshots': provenance,
        'limitations': ['Exact executable only; not an ABI for other TES3MP/OpenMW releases.',
                        'Live pointers still require readable-region, ownership and main-thread guards.',
                        'No injected hooks, no GPU rendering and no Windows game session were run by this ABI audit.',
                        'Game hour is not stored in SkyManager; native timer, sun direction and weather result colors provide verified lighting/advection inputs without inventing a time offset.'],
    }
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(json.dumps(result, indent=2) + '\n')
    print('PASS: exact native weather ABI,', len(SITES), 'instruction signatures,', len(provenance), 'primary-source files ->', OUT.name)


if __name__ == '__main__':
    main()
