"""Actual desktop OpenGL compile/render checks on an EGL surfaceless context.

Requires PyOpenGL and numpy; software timings are NOT TES3MP/GPU FPS results.
Usage: EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=1 python test_gl.py OUT
"""
import ctypes
import json
import os
from pathlib import Path
import statistics
import sys
import time
os.environ.setdefault('PYOPENGL_PLATFORM', 'egl')
os.environ.setdefault('EGL_PLATFORM', 'surfaceless')
from OpenGL import EGL
from OpenGL.GL import *
import numpy as np

root = Path(__file__).resolve().parents[1]
out = Path(sys.argv[1] if len(sys.argv) > 1 else 'weather_gl_results.json')
display = EGL.eglGetDisplay(EGL.EGL_DEFAULT_DISPLAY)
major, minor = EGL.EGLint(), EGL.EGLint()
assert EGL.eglInitialize(display, major, minor)
assert EGL.eglBindAPI(EGL.EGL_OPENGL_API)
attrs = (EGL.EGLint * 15)(EGL.EGL_SURFACE_TYPE, EGL.EGL_PBUFFER_BIT,
    EGL.EGL_RENDERABLE_TYPE, EGL.EGL_OPENGL_BIT,
    EGL.EGL_RED_SIZE, 8, EGL.EGL_GREEN_SIZE, 8, EGL.EGL_BLUE_SIZE, 8,
    EGL.EGL_ALPHA_SIZE, 8, EGL.EGL_DEPTH_SIZE, 0, EGL.EGL_NONE)
configs = (EGL.EGLConfig * 1)()
count = EGL.EGLint()
assert EGL.eglChooseConfig(display, attrs, configs, 1, count) and count.value
width, height = 256, 144
pbattrs = (EGL.EGLint * 5)(EGL.EGL_WIDTH, width, EGL.EGL_HEIGHT, height, EGL.EGL_NONE)
surface = EGL.eglCreatePbufferSurface(display, configs[0], pbattrs)
ctxattrs = (EGL.EGLint * 1)(EGL.EGL_NONE)
context = EGL.eglCreateContext(display, configs[0], EGL.EGL_NO_CONTEXT, ctxattrs)
assert EGL.eglMakeCurrent(display, surface, surface, context)
info = {name: glGetString(enum).decode() for name, enum in [
    ('vendor', GL_VENDOR), ('renderer', GL_RENDERER),
    ('opengl', GL_VERSION), ('glsl', GL_SHADING_LANGUAGE_VERSION)]}

def compile_shader(kind, text):
    s = glCreateShader(kind)
    glShaderSource(s, text)
    glCompileShader(s)
    assert glGetShaderiv(s, GL_COMPILE_STATUS), glGetShaderInfoLog(s).decode()
    return s

vert_body = (root / 'shaders/clouds.vert').read_text().split('\n', 1)[1]
body = (root / 'shaders/clouds.frag').read_text().split('\n', 1)[1]
programs = {}
for samples in [12, 20, 32]:
    for relief, depth in [(60, 45), (0, 0), (100, 100)]:
        defines = (f'#version 120\n#define BTW_STEPS {samples}\n#define BTW_LIGHT_STEPS {({12:1,20:2,32:3})[samples]}\n'
            f'#define BTW_RELIEF ({relief}.0/100.0)\n#define BTW_DEPTH ({depth}.0/100.0)\n')
        vert, frag = defines + vert_body, defines + body
        p = glCreateProgram()
        shaders = [compile_shader(GL_VERTEX_SHADER, vert), compile_shader(GL_FRAGMENT_SHADER, frag)]
        for s in shaders: glAttachShader(p, s)
        glLinkProgram(p)
        assert glGetProgramiv(p, GL_LINK_STATUS), glGetProgramInfoLog(p).decode()
        for s in shaders: glDeleteShader(s)
        if (relief, depth) == (60, 45): programs[samples] = p
        else: glDeleteProgram(p)

# Secondary driver check. Real OSG traversal/material/aliasing and native-like
# geometry are covered by tests/test_weather_osg53.py, not this isolated quad.
values={
 'btwCloudWeather':(.70,1.1,5500,4000), 'btwCloudShape':(1,.34,0,0),
 'btwCloudWind':(0,0,0,1), 'btwCloudEye':(0,0,0,0),
 'btwCloudSun':(.3,.2,.93,1), 'btwCloudSunColour':(.8,.8,.8,.48),
 'btwCloudAmbient':(.2,.2,.2,.18), 'btwCloudFog':(.4,.4,.4,0),
 'btwCloudViewRight':(1,0,0,0), 'btwCloudViewUp':(0,1,0,0), 'btwCloudViewBack':(0,0,1,0)}
glDisable(GL_DEPTH_TEST);glDisable(GL_BLEND);glDisable(GL_LIGHTING)
glViewport(0,0,width,height)
glMatrixMode(GL_PROJECTION);glLoadIdentity();glMatrixMode(GL_MODELVIEW);glLoadIdentity()
def draw(program,horizon=1,**changes):
 glUseProgram(program)
 for name,value in dict(values,**changes).items():glUniform4f(glGetUniformLocation(program,name),*value)
 glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT);glColor4f(1,1,1,horizon)
 glBegin(GL_QUADS)
 for v in [(-1,-1,.4),(1,-1,.4),(1,1,.4),(-1,1,.4)]:glVertex3f(*v)
 glEnd();glFinish()
 return np.frombuffer(glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE),np.uint8).reshape(height,width,4).copy()
checks=[];timings={}
for steps,program in programs.items():
 start=time.perf_counter();full=draw(program);timings[str(steps)]=(time.perf_counter()-start)*1000
 assert full[:,:,:3].max()>50 and full[:,:,3].max()>100 and full[:,:,3].std()>10
 assert draw(program,horizon=0)[:,:,3].max()==0
 assert draw(program,btwCloudWeather=(0,1.1,5500,4000))[:,:,3].max()==0
 night=draw(program,btwCloudSunColour=(.001,.001,.001,.48),btwCloudAmbient=(.006,.006,.006,.18))
 assert night[:,:,:3].mean()<full[:,:,:3].mean()*.2
 wind=draw(program,btwCloudWind=(3000,2000,0,1))
 assert np.abs(wind[:,:,3].astype(float)-full[:,:,3]).mean()>5
 parallax=draw(program,btwCloudEye=(1000,500,0,0))
 assert np.abs(parallax[:,:,3].astype(float)-full[:,:,3]).mean()>1
 glMaterialfv(GL_FRONT_AND_BACK,GL_EMISSION,[0,0,0,0]);glTexEnvfv(GL_TEXTURE_ENV,GL_TEXTURE_ENV_COLOR,[0,0,0,0])
 assert np.array_equal(draw(program),full)
 assert draw(program,btwCloudEye=(0,0,7000,0))[:,:,3].max()>50
 assert draw(program,btwCloudEye=(0,0,12000,0))[:,:,3].max()==0
 checks.append({'steps':steps,'nonblank_3d_density':True,'horizon_fade':True,'zero_coverage':True,'native_texture_material_alpha_independence':True,'night_tint':True,'world_wind_and_camera_parallax':True,'inside_and_above_volume':True})
assert glGetError()==GL_NO_ERROR
result={'environment':info,'resolution':[width,height],'shader_variants_compiled':9,'checks':checks,
 'software_first_draw_ms':timings,'limitation':'Isolated Mesa EGL quad driver check. First draw includes JIT; not game FPS, actual native NIF, Windows or user GPU. Actual OSG traversal is separately required.'}
out.parent.mkdir(parents=True,exist_ok=True);out.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result,indent=2))
for p in programs.values():glDeleteProgram(p)
EGL.eglMakeCurrent(display,EGL.EGL_NO_SURFACE,EGL.EGL_NO_SURFACE,EGL.EGL_NO_CONTEXT)
EGL.eglDestroyContext(display,context);EGL.eglDestroySurface(display,surface);EGL.eglTerminate(display)
