"""Fixture runner: real Lua 5.1/LuaJIT via Lupa, or installed Lua 5.4.

The ctypes fallback is solely for offline regression fixtures. It is not a
replacement for TES3MP's production LuaJIT compatibility tests.
"""
import ctypes
import ctypes.util
import importlib
from pathlib import Path


def runtimes():
    available = []
    for name in ('lua51', 'luajit21'):
        try:
            importlib.import_module('lupa.' + name)
        except ImportError:
            continue
        available.append(name)
    if not available:
        if not ctypes.util.find_library('lua5.4'):
            raise RuntimeError('Install lupa or an offline Lua 5.4 shared library')
        available.append('lua54')
    return tuple(available)


class Lua54:
    def __init__(self):
        P = ctypes.c_void_p
        self.lib = ctypes.CDLL(ctypes.util.find_library('lua5.4'))
        specs = {
            'luaL_newstate': (P, []), 'luaL_openlibs': (None, [P]),
            'lua_close': (None, [P]), 'luaL_loadstring': (ctypes.c_int, [P, ctypes.c_char_p]),
            'lua_pcallk': (ctypes.c_int, [P, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_longlong, P]),
            'lua_tolstring': (ctypes.c_char_p, [P, ctypes.c_int, P]),
            'lua_gettop': (ctypes.c_int, [P]), 'lua_settop': (None, [P, ctypes.c_int]),
            'lua_pushstring': (P, [P, ctypes.c_char_p]), 'lua_pushinteger': (None, [P, ctypes.c_longlong]),
            'lua_pushboolean': (None, [P, ctypes.c_int]), 'lua_pushnil': (None, [P]),
            'lua_pushvalue': (None, [P, ctypes.c_int]),
        }
        for name, (restype, argtypes) in specs.items():
            fn = getattr(self.lib, name)
            fn.restype, fn.argtypes = restype, argtypes
        self.state = self.lib.luaL_newstate()
        if not self.state:
            raise RuntimeError('Lua state creation failed')
        self.lib.luaL_openlibs(self.state)
        self.run('unpack=table.unpack; package.loaders=package.searchers; loadstring=load', (), 0)

    def close(self):
        if getattr(self, 'state', None):
            self.lib.lua_close(self.state)
            self.state = None

    def __del__(self):
        self.close()

    def check(self, code):
        if code:
            error = self.lib.lua_tolstring(self.state, -1, None)
            raise RuntimeError(error.decode('utf-8', 'replace') if error else 'Lua failure')

    def push(self, value):
        if value is None:
            self.lib.lua_pushnil(self.state)
        elif isinstance(value, bool):
            self.lib.lua_pushboolean(self.state, value)
        elif isinstance(value, int):
            self.lib.lua_pushinteger(self.state, value)
        elif isinstance(value, str):
            self.lib.lua_pushstring(self.state, value.encode())
        else:
            raise TypeError(type(value))

    def run(self, source, args=(), results=0):
        self.check(self.lib.luaL_loadstring(self.state, source.encode()))
        for value in args:
            self.push(value)
        self.check(self.lib.lua_pcallk(self.state, len(args), results, 0, 0, None))

    def __call__(self, *args):
        # A fixture returns one Lua function, retained at stack index 1.
        self.lib.lua_pushvalue(self.state, 1)
        for value in args:
            self.push(value)
        self.check(self.lib.lua_pcallk(self.state, len(args), 1, 0, 0, None))
        value = self.lib.lua_tolstring(self.state, -1, None)
        if value is None:
            raise RuntimeError('Fixture returned a non-string value')
        result = value.decode()
        self.lib.lua_settop(self.state, 1)
        return result


def game(runtime, source, *args):
    if runtime == 'lua54':
        lua = Lua54()
        lua.run(source, args, 1)
        return lua
    lua = importlib.import_module('lupa.' + runtime).LuaRuntime(unpack_returned_tuples=True)
    return lua.execute(source, *args)


def script(runtime, path, root):
    source = Path(path).read_text(encoding='utf-8')
    if runtime == 'lua54':
        lua = Lua54()
        try:
            lua.run('arg={[1]=(...)}', (str(root),))
            lua.run(source)
        finally:
            lua.close()
    else:
        lua = importlib.import_module('lupa.' + runtime).LuaRuntime(unpack_returned_tuples=True)
        lua.globals().arg = lua.table_from({1: str(root)})
        lua.execute(source)
